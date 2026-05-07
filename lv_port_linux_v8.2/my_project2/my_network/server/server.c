#include "server.h"
#include "../../ui_files/inc/export_appointment.h"

#include <time.h>
#include "../../ui_files/inc/time_weather_client.h"

#include "../../../../cJSON.h"
#include "../../ui_files/inc/appointment_catalog.h"
#include "../../ui_files/inc/store_appointment.h"

int client_fds[MAX_CLIENTS];
volatile int g_stop_server = 0;

// --- 基础网络初始化 ---
int init_net(int port) {
    int server_fd;
    struct sockaddr_in server_addr;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("[Server] socket error");
        return -1;
    }

    // 设置端口复用，防止重启后端口被占用
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("[Server] bind error");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, BACKLOG) == -1) {
        perror("[Server] listen error");
        close(server_fd);
        return -1;
    }
    return server_fd;
}

// --- 业务逻辑：处理上传 ---
void handle_upload(int client_fd, packet_t *pkg) {
    char full_path[512] = {0};
    sprintf(full_path, "%s/%s", CLOUD_ROOT, pkg->fname);

    printf("[Server] 正在处理上传: %s -> %s (%ld 字节)\n", pkg->fname, full_path, pkg->fsize);
    umask(0000); // 确保创建的文件权限为 0777
    int fd = open(full_path, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (fd == -1) {
        perror("[Server] 创建本地文件失败");
        return;
    }

    char buf[1024];
    int total_recv = 0;
    while (total_recv < pkg->fsize) {
        int read_size = (pkg->fsize - total_recv) > (int)sizeof(buf) ? (int)sizeof(buf) : (pkg->fsize - total_recv);
        int n = read(client_fd, buf, read_size);
        if (n <= 0) {
            perror("[Server] 接收文件内容中途断开");
            break;
        }
        write(fd, buf, n);
        total_recv += n;
    }
    printf("[Server] 文件上传成功: %s, 实际保存: %d 字节\n", full_path, total_recv);
    close(fd);
}

// --- 业务逻辑：处理下载 ---
void handle_download(int client_fd, packet_t *pkg) {
    char full_path[512] = {0};
    sprintf(full_path, "%s/%s", CLOUD_ROOT, pkg->fname);

    printf("[Server] 收到下载请求: 文件名=%s -> %s\n", pkg->fname, full_path);
    int fd = open(full_path, O_RDONLY);
    if (fd == -1) {
        perror("[Server] 打开文件失败");
        pkg->status = -1; // 标记失败
        pkg->fsize = 0;
        write(client_fd, pkg, sizeof(packet_t)); // 回复失败包
        return;
    }

    pkg->fsize = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET); // 拨回开头准备读取
    pkg->status = 0; // 标记成功

    // 发送确认回执包给客户端
    write(client_fd, pkg, sizeof(packet_t));
    printf("[Server] 文件存在，大小: %ld 字节，准备发送...\n", pkg->fsize);

    char buf[1024];
    int n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        write(client_fd, buf, n);
    }
    printf("[Server] 文件发送完毕: %s\n", full_path);
    close(fd);
}

// --- 业务逻辑：处理目录检索 ---
void handle_list(int client_fd, packet_t *pkg) {
    char target_dir[512] = {0};
    
    // 安全性检查：防止路径穿越
    if (strstr(pkg->fname, "..")) {
        printf("[Server] 拒绝非法路径请求: %s\n", pkg->fname);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }

    // 拼接云盘根目录：如果客户端传 "." 则打开 CLOUD_ROOT，否则打开 CLOUD_ROOT/xxx
    if (strcmp(pkg->fname, ".") == 0 || strlen(pkg->fname) == 0) {
        sprintf(target_dir, "%s", CLOUD_ROOT);
    } else {
        sprintf(target_dir, "%s/%s", CLOUD_ROOT, pkg->fname);
    }
    
    printf("[Server] 收到目录检索请求: %s\n", target_dir);
    
    char list_buf[4096] = {0}; 
    DIR *dp = opendir(target_dir);
    if (dp == NULL) {
        perror("[Server] opendir error");
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }

    struct dirent *ptr;
    while ((ptr = readdir(dp)) != NULL) {
        if (strcmp(ptr->d_name, ".") == 0) continue;
        
        // 如果是根目录，屏蔽 ..
        if (strcmp(target_dir, CLOUD_ROOT) == 0 && strcmp(ptr->d_name, "..") == 0) continue;

        if (ptr->d_type == DT_DIR) {
            strcat(list_buf, "[DIR]");
        }
        strcat(list_buf, ptr->d_name);
        strcat(list_buf, "\n");
    }
    closedir(dp);


    // 封装回执包
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_LIST;
    response_pkg.fsize = strlen(list_buf);
    response_pkg.status = 0;

    // 先发包头
    write(client_fd, &response_pkg, sizeof(packet_t));
    
    // 再发具体的列表
    if (response_pkg.fsize > 0) {
        write(client_fd, list_buf, response_pkg.fsize);
    }
    
    printf("[Server] 目录列表已发送 (%ld 字节)\n", response_pkg.fsize);

}

// --- 日志记录逻辑 ---
void record_user_log(const char *username, const char *password, const char *action) {
    // 确保目录存在（这里直接打开 data 下的文件）
    FILE *fp = fopen("../../../data/user_logs.txt", "a");
    if (fp) {
        time_t now = time(NULL);
        char *time_str = ctime(&now);
        if (time_str) {
            time_str[strlen(time_str) - 1] = '\0'; // 去掉换行符
            fprintf(fp, "[%s] 用户: %-10s | 凭据: %-20s | 动作: %s\n", time_str, username, password, action);
        }
        fclose(fp);
    }
}

// --- 客户端线程业务分配 ---
void *client_service(void *args) {
    int client_fd = *(int *)args;
    free(args);
    packet_t pkg;
    char current_ip[32] = "Unknown";

    // 获取当前客户端的 IP
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (connected_clients[i].fd == client_fd) {
            strncpy(current_ip, connected_clients[i].ip, sizeof(current_ip));
            break;
        }
    }

    printf("\033[1;32m[Server] 线程开始处理客户端 %d (%s)\033[0m\n", client_fd, current_ip);
    record_user_log("Unknown", "N/A", "Login (Socket Connected)");


    while (1) {
        memset(&pkg, 0, sizeof(packet_t));
        // 第一步：强制接收定长的协议头
        int len = recv(client_fd, &pkg, sizeof(packet_t), 0);

        if (len <= 0) {
            printf("\033[1;31m[Server] 客户端 %d (%s) 已断开\033[0m\n", client_fd, current_ip);
            record_user_log("Unknown", "N/A", "Logout (Socket Disconnected)");
            goto client_exit;
        }

        // 第二步：分发任务
        switch (pkg.opt) {
            case OPT_UPLOAD:   
                printf("\033[1;34m[Real-time] 收到上传请求 (IP: %s)\033[0m\n", current_ip);
                handle_upload(client_fd, &pkg);   
                break;
            case OPT_DOWNLOAD: 
                printf("\033[1;34m[Real-time] 收到下载请求 (IP: %s)\033[0m\n", current_ip);
                handle_download(client_fd, &pkg); 
                break;
            case OPT_LIST:     
                handle_list(client_fd, &pkg);     
                break;
            case OPT_WEATHER:  
                handle_weather(client_fd, &pkg);  
                break;
            case OPT_APPOINTMENTS: 
                handle_appointments(client_fd, &pkg); 
                break;
            case OPT_REGISTER: 
                printf("\033[1;35m[Real-time] 正在处理预约挂号 (IP: %s)\033[0m\n", current_ip);
                handle_register(client_fd, &pkg); 
                break;

            case OPT_GET_DOCTORS: 
                handle_get_doctors(client_fd, &pkg); 
                break;
            case OPT_GET_SCHEDULE: 
                handle_get_schedule(client_fd, &pkg); 
                break;
            case OPT_LOGIN:
                printf("\033[1;34m[Real-time] 用户登录报告 (IP: %s, 信息: %s)\033[0m\n", current_ip, pkg.fname);
                // fname 格式约定为 "姓名|身份证"
                char login_name[32] = {0}, login_id[20] = {0};
                char *sep_ptr = strstr(pkg.fname, "|");
                if (sep_ptr) {
                    *sep_ptr = '\0';
                    strncpy(login_name, pkg.fname, 31);
                    strncpy(login_id, sep_ptr + 1, 19);
                    record_user_log(login_name, login_id, "Login (App Input)");
                    
                    // 更新全局在线列表中的患者身份
                    for (int i = 0; i < MAX_CLIENTS; i++) {
                        if (connected_clients[i].fd == client_fd) {
                            strncpy(connected_clients[i].patient_name, login_name, 31);
                            strncpy(connected_clients[i].id_number, login_id, 19);
                            break;
                        }
                    }
                }
                break;

            case OPT_EXIT:     
                printf("\033[1;31m[Server] 客户端 %d 请求退出\033[0m\n", client_fd);
                record_user_log("Unknown", "N/A", "Logout (Active Exit)");
                goto client_exit;
            default:
                printf("[Server] 收到未知操作码: %d\n", pkg.opt);
                break;
        }
    }


client_exit:
    close(client_fd);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (client_fds[i] == client_fd) {
            client_fds[i] = -1;
            connected_clients[i].fd = -1;
            strcpy(connected_clients[i].ip, "N/A");
            strcpy(connected_clients[i].patient_name, "N/A");
            strcpy(connected_clients[i].id_number, "N/A");
        }
    }

    return NULL;
}



// --- 处理天气请求 ---
void handle_weather(int client_fd, packet_t *pkg) {
    (void)pkg;
    seniverse_weather_info_t weather_info;

    memset(&weather_info, 0, sizeof(weather_info));
    time_weather_client_fetch_weather(SENIVERSE_API_KEY, SENIVERSE_LOCATION, &weather_info);
    
    // 构建响应字符串
    char response[256];
    if (weather_info.success) {
        snprintf(response, sizeof(response), "天气: %s %s°C", weather_info.weather_text, weather_info.temperature);
        printf("[Server] 获取天气成功: %s %s°C\n", weather_info.weather_text, weather_info.temperature);
    } else {
        snprintf(response, sizeof(response), "天气: 不可用");
        printf("[Server] 获取天气失败: %s\n", weather_info.error_message);
    }
    
    // 发送响应包头
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_WEATHER;
    response_pkg.status = weather_info.success ? 0 : -1;
    response_pkg.fsize = strlen(response);
    write(client_fd, &response_pkg, sizeof(response_pkg));
    // 发送响应数据
    write(client_fd, response, response_pkg.fsize);
    printf("[Server] 天气数据已发送: %s\n", response);
}

// --- 处理预约数据请求 ---
void handle_appointments(int client_fd, packet_t *pkg) {
    (void)pkg;
    // 读取两个文件的内容

    const char *files[] = {"../../../data/appointments.txt", "../../../data/gec_appointments.txt"};
    char combined[4096] = {0};
    for (int i = 0; i < 2; i++) {
        FILE *fp = fopen(files[i], "r");
        if (fp) {
            char buffer[2048];
            while (fgets(buffer, sizeof(buffer), fp)) {
                strcat(combined, buffer);
            }
            fclose(fp);
        } else {
            strcat(combined, "[File not found: ");
            strcat(combined, files[i]);
            strcat(combined, "]\n");
        }
    }
    
    // 发送响应包头
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_APPOINTMENTS;
    response_pkg.status = 0;
    response_pkg.fsize = strlen(combined);
    write(client_fd, &response_pkg, sizeof(response_pkg));
    // 发送响应数据
    if (response_pkg.fsize > 0) {
        write(client_fd, combined, response_pkg.fsize);
    }
    printf("[Server] 预约数据已发送，大小: %ld 字节\n", response_pkg.fsize);
}

// --- 处理预约挂号请求 ---
void handle_register(int client_fd, packet_t *pkg) {
    char *json_data = NULL;
    
    // 如果 fsize > 0，说明 JSON 在后续负载中
    if (pkg->fsize > 0) {
        json_data = (char *)malloc(pkg->fsize + 1);
        int total_recv = 0;
        while (total_recv < pkg->fsize) {
            int n = read(client_fd, json_data + total_recv, pkg->fsize - total_recv);
            if (n <= 0) break;
            total_recv += n;
        }
        json_data[total_recv] = '\0';
    } else {
        // 否则尝试从 fname 读取
        json_data = strdup(pkg->fname);
    }

    cJSON *root = cJSON_Parse(json_data);
    if (root == NULL) {
        printf("[Server] 无效的JSON数据: %s\n", json_data ? json_data : "NULL");
        if (json_data) free(json_data);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }
    
    const char *name = cJSON_GetStringValue(cJSON_GetObjectItem(root, "name"));
    const char *id_num = cJSON_GetStringValue(cJSON_GetObjectItem(root, "id_number"));
    const char *department = cJSON_GetStringValue(cJSON_GetObjectItem(root, "department"));
    const char *doctor = cJSON_GetStringValue(cJSON_GetObjectItem(root, "doctor"));
    const char *date = cJSON_GetStringValue(cJSON_GetObjectItem(root, "date"));
    const char *time = cJSON_GetStringValue(cJSON_GetObjectItem(root, "time"));
    const char *mode = cJSON_GetStringValue(cJSON_GetObjectItem(root, "mode"));
    
    if (name == NULL || id_num == NULL || department == NULL || doctor == NULL || date == NULL || time == NULL || mode == NULL) {
        printf("[Server] 预约信息不完整\n");
        cJSON_Delete(root);
        if (json_data) free(json_data);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }
    
    printf("\033[1;35m[Server] 收到预约挂号请求: %s (%s) -> %s\033[0m\n", name, id_num, doctor);
    
    // 记录用户凭据和操作到日志
    record_user_log(name, id_num, "Registration/Appointment");
    
    // 【新增】更新该客户端关联的患者信息，以便在服务器报表中实时显示
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (connected_clients[i].fd == client_fd) {
            strncpy(connected_clients[i].patient_name, name, 31);
            strncpy(connected_clients[i].id_number, id_num, 19);
            break;
        }
    }
    
    int result = add_appointment(name, id_num, department, doctor, date, time, mode);
    if (result == 0) {
        // 自动保存到文件
        export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
        export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
    }



    cJSON_Delete(root);
    if (json_data) free(json_data);
    
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_REGISTER;
    response_pkg.status = result == 0 ? 0 : -1;
    response_pkg.fsize = 0;
    write(client_fd, &response_pkg, sizeof(response_pkg));
    
    printf("[Server] 预约挂号处理结果: %s\n", result == 0 ? "成功" : "失败");
}

// --- 获取医生列表 ---
void handle_get_doctors(int client_fd, packet_t *pkg) {
    char department[128] = {0};
    snprintf(department, sizeof(department), "%s", pkg->fname);

    
    printf("[Server] 收到医生列表请求，科室: %s\n", department);
    
    // 构建医生列表JSON
    cJSON *root = cJSON_CreateObject();
    cJSON *doctors_array = cJSON_CreateArray();
    
    int dept_index = -1;
    int dept_count = appointment_catalog_get_department_count();
    for (int i = 0; i < dept_count; i++) {
        if (strcmp(appointment_catalog_get_department(i), department) == 0) {
            dept_index = i;
            break;
        }
    }
    
    if (dept_index == -1) {
        printf("[Server] 科室不存在: %s\n", department);
        cJSON_Delete(root);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }
    
    int doctor_count = appointment_catalog_get_doctor_count(dept_index);
    for (int i = 0; i < doctor_count; i++) {
        const char *doctor_name = appointment_catalog_get_doctor(dept_index, i);
        const char *intro = appointment_catalog_get_doctor_intro(department, doctor_name);
        
        cJSON *doctor_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(doctor_obj, "name", doctor_name);
        cJSON_AddStringToObject(doctor_obj, "intro", intro);
        
        cJSON_AddItemToArray(doctors_array, doctor_obj);
    }
    
    cJSON_AddItemToObject(root, "doctors", doctors_array);
    cJSON_AddStringToObject(root, "department", department);
    
    char *json_str = cJSON_PrintUnformatted(root);
    if (json_str == NULL) {
        printf("[Server] JSON生成失败\n");
        cJSON_Delete(root);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }
    
    // 发送响应包头
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_GET_DOCTORS;
    response_pkg.status = 0;
    response_pkg.fsize = strlen(json_str);
    write(client_fd, &response_pkg, sizeof(response_pkg));
    // 发送响应数据
    if (response_pkg.fsize > 0) {
        write(client_fd, json_str, response_pkg.fsize);
    }
    
    printf("[Server] 医生列表已发送，共 %d 位医生\n", doctor_count);
    
    free(json_str);
    cJSON_Delete(root);
}

// --- 获取医生排班信息 ---
void handle_get_schedule(int client_fd, packet_t *pkg) {
    // 解析请求数据：格式为"科室|医生"或"医生"
    char request[128] = {0};
    snprintf(request, sizeof(request), "%s", pkg->fname);
    
    printf("[Server] 收到排班查询请求: %s\n", request);
    
    char department[128] = {0};
    char doctor[128] = {0};

    
    char *sep = strstr(request, "|");
    if (sep != NULL) {
        *sep = '\0';
        snprintf(department, sizeof(department), "%s", request);
        snprintf(doctor, sizeof(doctor), "%s", sep + 1);
    } else {
        // 默认为骨科，因为不知道科室
        snprintf(department, sizeof(department), "骨科");
        snprintf(doctor, sizeof(doctor), "%s", request);
    }
    
    // 构建排班信息JSON
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "department", department);
    cJSON_AddStringToObject(root, "doctor", doctor);
    
    // 获取未来7天的排班
    cJSON *schedule_array = cJSON_CreateArray();
    
    for (int day = 0; day < 7; day++) {
        char date[16] = {0};
        appointment_catalog_get_date_text(day, date, sizeof(date));
        
        cJSON *day_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(day_obj, "date", date);
        
        // 上午剩余号源
        int morning_remaining = appointment_catalog_get_remaining_slots(department, doctor, date, "上午");
        cJSON_AddNumberToObject(day_obj, "morning_remaining", morning_remaining);
        
        // 下午剩余号源
        int afternoon_remaining = appointment_catalog_get_remaining_slots(department, doctor, date, "下午");
        cJSON_AddNumberToObject(day_obj, "afternoon_remaining", afternoon_remaining);
        
        // 总号源
        int morning_total = appointment_catalog_get_total_slots(department, doctor, "上午");
        int afternoon_total = appointment_catalog_get_total_slots(department, doctor, "下午");
        cJSON_AddNumberToObject(day_obj, "morning_total", morning_total);
        cJSON_AddNumberToObject(day_obj, "afternoon_total", afternoon_total);
        
        cJSON_AddItemToArray(schedule_array, day_obj);
    }
    
    cJSON_AddItemToObject(root, "schedule", schedule_array);
    
    char *json_str = cJSON_PrintUnformatted(root);
    if (json_str == NULL) {
        printf("[Server] JSON生成失败\n");
        cJSON_Delete(root);
        pkg->status = -1;
        write(client_fd, pkg, sizeof(packet_t));
        return;
    }
    
    // 发送响应包头
    packet_t response_pkg;
    memset(&response_pkg, 0, sizeof(response_pkg));
    response_pkg.opt = OPT_GET_SCHEDULE;
    response_pkg.status = 0;
    response_pkg.fsize = strlen(json_str);
    write(client_fd, &response_pkg, sizeof(response_pkg));
    // 发送响应数据
    if (response_pkg.fsize > 0) {
        write(client_fd, json_str, response_pkg.fsize);
    }
    
    printf("[Server] 排班信息已发送\n");
    
    free(json_str);
    cJSON_Delete(root);
}

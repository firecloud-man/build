#include "server.h"

// 封装主循环，服务器启动函数（使用线程池）
void server_run(int server_fd, thread_pool_t *pool) {
    (void)pool;
    struct sockaddr_in client_addr;

    socklen_t cli_len = sizeof(client_addr);

    while (!g_stop_server) {
        int new_client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &cli_len);
        if (new_client_fd == -1) {
            if (g_stop_server) {
                printf("[Server] 服务器正在关闭，停止接受新连接\n");
                break;
            }
            perror("[Server] accept error");
            continue;
        }

        int i;
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (client_fds[i] == -1) {
                client_fds[i] = new_client_fd;
                break;
            }
        }

        if (i == MAX_CLIENTS) {
            printf("[Server] 警告：已达最大连接数，拒绝连接 %d\n", new_client_fd);
            close(new_client_fd);
            continue;
        }

        // 分配内存存储client_fd（将由client_service释放）
        int *p_fd = malloc(sizeof(int));
        if (p_fd == NULL) {
            perror("[Server] malloc error");
            close(new_client_fd);
            continue;
        }
        *p_fd = new_client_fd;
        
        // 直接处理客户端（单线程模式）
        client_service(p_fd);  // client_service内部会释放p_fd
        
        printf("[Server] 客户端连接处理完成，套接字: %d\n", new_client_fd);
    }
    printf("[Server] 服务器循环已退出\n");
}

#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include "../../ui_files/inc/appointment_catalog.h"
#include "../../ui_files/inc/store_appointment.h"
#include "../../ui_files/inc/export_appointment.h"
#include "../../ui_files/inc/import_appointment.h"

// 信号处理函数
static void signal_handler(int sig) {
    (void)sig;
    g_stop_server = 1;
    printf("\n[Server] 收到停止信号，正在优雅关闭...\n");
}

// 标准输入监听线程：实现输入 "exit" 退出
void *stdin_monitor(void *arg) {
    (void)arg;
    char cmd[256];
    while (!g_stop_server) {
        if (fgets(cmd, sizeof(cmd), stdin) != NULL) {
            // 移除换行符
            cmd[strcspn(cmd, "\n")] = 0;

            if (strncmp(cmd, "exit", 4) == 0) {
                g_stop_server = 1;
                printf("[Server] 用户输入 exit，准备退出服务器...\n");
                break;
            }
            else if (strncmp(cmd, "msg ", 4) == 0) {
                // 广播消息: msg <内容>
                char *message = cmd + 4;
                printf("[Server] 准备广播消息: [%s]\n", message);
                
                packet_t broadcast_pkg;
                memset(&broadcast_pkg, 0, sizeof(broadcast_pkg));
                broadcast_pkg.opt = OPT_BROADCAST;
                snprintf(broadcast_pkg.fname, sizeof(broadcast_pkg.fname), "%s", message);
                
                int count = 0;
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (connected_clients[i].fd != -1) {
                        if (send(connected_clients[i].fd, &broadcast_pkg, sizeof(broadcast_pkg), 0) > 0) {
                            count++;
                        }
                    }
                }
                printf("[Server] 消息已推送至 %d 个终端。\n", count);
            }
            else if (strncmp(cmd, "del ", 4) == 0) {
                // 命令格式: del 姓名
                char name[32] = {0};
                if (sscanf(cmd + 4, "%s", name) == 1) {
                    printf("[Server] 正在尝试按姓名删除预约: %s ...\n", name);
                    if (delete_appointment_by_name(name) == 0) {
                        printf("\033[1;32m[Server] 删除成功!\033[0m\n");
                        // 强制写回文件
                        export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
                        export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
                        
                        // 同时清除在线列表中的关联身份
                        for (int i = 0; i < MAX_CLIENTS; i++) {
                            if (strcmp(connected_clients[i].patient_name, name) == 0) {
                                strcpy(connected_clients[i].patient_name, "N/A");
                                strcpy(connected_clients[i].id_number, "N/A");
                            }
                        }
                    } else {
                        printf("\033[1;31m[Server] 删除失败: 未找到姓名为 %s 的预约记录。\033[0m\n", name);
                    }
                } else {
                    printf("[Server] 错误: del 命令格式为 'del <姓名>'\n");
                }
            }
        }
    }

    return NULL;
}

client_info_t connected_clients[MAX_CLIENTS];

// 显示服务器状态

void print_server_status() {
    int active_count = 0;
    printf("\n" "================ 服务器实时状态报表 ================\n");
    printf("本地服务器 IP: 192.168.5.179 | 监听端口: %d\n", SERVER_PORT);
    
    printf("当前在线终端及预约信息:\n");
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (connected_clients[i].fd != -1) {
            printf("  - [%d] 终端 IP: %-15s", active_count + 1, connected_clients[i].ip);
            
            // 查找该 IP 关联的患者是否有预约
            if (strcmp(connected_clients[i].patient_name, "N/A") != 0) {
                printf(" | 患者: %-8s", connected_clients[i].patient_name);
                node_p app = find_appointment(connected_clients[i].patient_name, connected_clients[i].id_number);
                if (app) {
                    printf(" | \033[1;32m预约医生: %-8s (%s)\033[0m", app->details.doctor, app->details.department);
                } else {
                    printf(" | 暂无有效预约");
                }
            } else {
                printf(" | 尚未登录/识别身份");
            }
            printf("\n");
            active_count++;
        }
    }
    if (active_count == 0) printf("  - 暂无终端连接\n");

    printf("\n--- 全院医生号源实时监控 ---\n");

    char today[16];
    appointment_catalog_get_today(today, sizeof(today));
    printf("日期: %s\n", today);

    int dept_count = appointment_catalog_get_department_count();
    for (int i = 0; i < dept_count; i++) {
        const char *dept_name = appointment_catalog_get_department(i);
        int doc_count = appointment_catalog_get_doctor_count(i);
        for (int j = 0; j < doc_count; j++) {
            const char *doc_name = appointment_catalog_get_doctor(i, j);
            int morning = appointment_catalog_get_remaining_slots(dept_name, doc_name, today, "上午");
            int afternoon = appointment_catalog_get_remaining_slots(dept_name, doc_name, today, "下午");
            printf("  [%-6s] %-8s 医生: 上午(%d) | 下午(%d)\n", dept_name, doc_name, morning, afternoon);
        }
    }
    printf("====================================================\n");
}

int main() {
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // 初始化业务数据
    init_appointment_list();
    import_appointments_from_file("../../data/appointments.txt");
    import_appointments_from_file("../../data/gec_appointments.txt");

    
    // 1. 初始化网络
    int server_fd = init_net(SERVER_PORT);
    if (server_fd == -1) return -1;

    printf("[Server] 服务器启动成功，监听端口: %d...\n", SERVER_PORT);
    printf("[Server] 输入 'exit' 可停止服务器。\n");

    // 2. 初始化客户端管理数组
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_fds[i] = -1;
        connected_clients[i].fd = -1;
        strcpy(connected_clients[i].ip, "N/A");
        strcpy(connected_clients[i].patient_name, "N/A");
        strcpy(connected_clients[i].id_number, "N/A");
    }

    
    // 3. 启动输入监听线程
    pthread_t monitor_thread;
    pthread_create(&monitor_thread, NULL, stdin_monitor, NULL);
    pthread_detach(monitor_thread);

    time_t last_status_time = 0;

    while (!g_stop_server) {
        // 每 20 秒打印一次完整状态，或者在有操作时打印
        if (time(NULL) - last_status_time >= 20) {
            print_server_status();
            last_status_time = time(NULL);
        }

        struct sockaddr_in client_addr;
        socklen_t cli_len = sizeof(client_addr);
        
        struct timeval tv = {1, 0};
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(server_fd, &rfds);
        
        int retval = select(server_fd + 1, &rfds, NULL, NULL, &tv);
        if (retval <= 0) continue;

        int new_client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &cli_len);
        if (new_client_fd == -1) continue;

        char *client_ip = inet_ntoa(client_addr.sin_addr);
        printf("\033[1;32m[Server] 检测到新连接! 板子 IP: %s\033[0m\n", client_ip);

        int i;
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (client_fds[i] == -1) {
                client_fds[i] = new_client_fd;
                connected_clients[i].fd = new_client_fd;
                strncpy(connected_clients[i].ip, client_ip, sizeof(connected_clients[i].ip));
                break;
            }
        }

        if (i == MAX_CLIENTS) {
            close(new_client_fd);
            continue;
        }

        int *p_fd = malloc(sizeof(int));
        *p_fd = new_client_fd;
        pthread_t tid;
        pthread_create(&tid, NULL, client_service, p_fd);
        pthread_detach(tid);
    }
    
    printf("[Server] 正在停止服务器...\n");
    close(server_fd);
    return 0;
}

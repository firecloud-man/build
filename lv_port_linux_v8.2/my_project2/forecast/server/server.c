#include "server.h"

int client_fds[MAX_CLIENTS];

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

    printf("[Server] 正在处理上传: %s -> %s (%d 字节)\n", pkg->fname, full_path, pkg->fsize);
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
    printf("[Server] 文件存在，大小: %d 字节，准备发送...\n", pkg->fsize);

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
    
    printf("[Server] 目录列表已发送 (%d 字节)\n", response_pkg.fsize);

}

// --- 客户端线程业务分配 ---
void *client_service(void *args) {
    int client_fd = *(int *)args;
    free(args);
    packet_t pkg;

    printf("[Server] 新客户端已接入，套接字: %d\n", client_fd);

    while (1) {
        memset(&pkg, 0, sizeof(packet_t));
        // 第一步：强制接收定长的协议头
        int len = recv(client_fd, &pkg, sizeof(packet_t), 0);

        if (len <= 0) {
            printf("[Server] 客户端 %d 已断开\n", client_fd);
            goto client_exit;
        }

        // 第二步：分发任务
        switch (pkg.opt) {
            case OPT_UPLOAD:   handle_upload(client_fd, &pkg);   break;
            case OPT_DOWNLOAD: handle_download(client_fd, &pkg); break;
            case OPT_LIST:     handle_list(client_fd, &pkg);     break;
            case OPT_EXIT:     
                printf("[Server] 客户端 %d 请求退出\n", client_fd);
                goto client_exit;
            default:
                printf("[Server] 收到未知操作码: %d\n", pkg.opt);
                break;
        }
    }

client_exit:
    close(client_fd);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (client_fds[i] == client_fd) client_fds[i] = -1;
    }
    return NULL;
}

#include "server.h"

// 封装主循环，服务器启动函数
void server_run(int server_fd) {
    struct sockaddr_in client_addr;
    socklen_t cli_len = sizeof(client_addr);

    while (1) {
        int new_client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &cli_len);
        if (new_client_fd == -1) {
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

        pthread_t tid;
        int *p_fd = malloc(sizeof(int));
        *p_fd = new_client_fd;
        
        if (pthread_create(&tid, NULL, client_service, p_fd) != 0) {
            perror("[Server] pthread create error");
            free(p_fd);
            close(new_client_fd);
            continue;
        }
        pthread_detach(tid); 
    }
}

int main() {
    // 1. 初始化网络
    int server_fd = init_net(SERVER_PORT);
    if (server_fd == -1) return -1;

    printf("[Server] 服务器启动成功，监听端口: %d...\n", SERVER_PORT);

    // 2. 初始化数组管理套接字
    for (int i = 0; i < MAX_CLIENTS; i++) client_fds[i] = -1;

    // 3. 运行服务器循环
    server_run(server_fd);

    close(server_fd);
    return 0;
}

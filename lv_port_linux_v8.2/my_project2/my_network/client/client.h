#ifndef CLIENT_H
#define CLIENT_H

extern int g_server_fd; // 全局服务器连接套接字


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include "../../protocol.h"

// 初始化网络并连接服务器
// 参数: ip - 服务器IP, port - 服务器端口
// 返回: 成功返回 socket 描述符，失败返回 -1
int client_connect(const char *ip, int port);

// 关闭连接
void close_net(int ser_fd);

// 发送协议数据包
// 返回: 成功返回发送字节数，失败返回 -1
int send_pkg(int ser_fd, packet_t *pkg);

// 上传文件
// 返回: 成功返回 0，失败返回 -1
int upload_file(int ser_fd, const char *local_path);

// 下载文件
// 返回: 成功返回 0，失败返回 -1
int download_file(int ser_fd, const char *fname);

// 查看远程文件列表
// 返回: 成功返回 0，失败返回 -1
int list_files(int ser_fd, const char *dir_path);

// 请求天气数据
// 返回: 成功返回 0，失败返回 -1，数据通过buffer返回
int request_weather(int ser_fd, char *buffer, size_t buffer_size);

// 请求预约数据
// 返回: 成功返回 0，失败返回 -1，数据通过buffer返回
int request_appointments(int ser_fd, char *buffer, size_t buffer_size);

#endif // CLIENT_H

#ifndef SERVER_H
#define SERVER_H

#include <stdio.h>      //   printf, perror (标准输入输出)
#include <stdlib.h>     //   malloc, free, exit (标准库函数)
#include <string.h>     //   memset, strlen, strcmp (字符串及内存操作)
#include <unistd.h>     //   read, write, close (Linux 系统调用)
#include <sys/socket.h> //   socket, bind, listen, accept, send, recv (网络编程核心)
#include <netinet/in.h> //   struct sockaddr_in, htons (互联网地址族及字节序转换)
#include <arpa/inet.h>  //   inet_addr, inet_ntoa (IP地址字符串与二进制转换)
#include <pthread.h>    //   pthread_create, pthread_detach (多线程支持)
#include <sys/types.h>  //  数据类型定义 (如 pid_t, mode_t 等)
#include <sys/stat.h>   //   open 函数的权限宏
#include <fcntl.h>      //   open, fcntl (文件控制操作)
#include <dirent.h>
#include "../../protocol.h" // 引入应用层通信协议包
#include "thread_pool.h" // 线程池支持

// 服务器配置
#define MAX_CLIENTS 10  
#define SERVER_PORT 8888 
#define BACKLOG 5       
#define CLOUD_ROOT "cloud_files"  // 【新增】云盘根目录


// 客户端信息结构体
typedef struct {
    int fd;
    char ip[32];
    char patient_name[32]; // 【新增】当前登录的患者姓名
    char id_number[20];    // 【新增】当前登录的患者身份证
} client_info_t;


// 全局变量声明
extern int client_fds[MAX_CLIENTS];
extern client_info_t connected_clients[MAX_CLIENTS];
extern volatile int g_stop_server;


// --- 核心功能函数声明 ---

/* 
 * 初始化服务器网络环境
 * 封装了 socket创建、端口复用、bind和listen。成功返回 ser_fd，失败返回 -1。
 */
int init_net(int port);

/* 
 * 客户端服务线程函数
 * 负责循环接收该客户端的协议包头，并根据操作码(opt)分发到具体的处理函数。
 */
void *client_service(void *args);

/* 
 * 处理文件上传业务
 * 在服务器本地创建文件，并精准循环接收客户端发来的字节流写入磁盘。
 */
void handle_upload(int client_fd, packet_t *pkg);

/* 
 * 处理文件下载业务
 * 检查文件是否存在，发送回执包告知大小，随后循环读取磁盘数据发送给客户端。
 */
void handle_download(int client_fd, packet_t *pkg);

/* 
 * 处理文件列表检索业务
 * 扫描指定目录（来自 pkg->fname），将所有文件名拼接后发送给客户端。
 */
void handle_list(int client_fd, packet_t *pkg);

/* 
 * 处理天气数据请求
 * 从心知天气API获取当前天气数据并发送给客户端。
 */
void handle_weather(int client_fd, packet_t *pkg);

/* 
 * 处理预约数据请求
 * 读取appointments.txt和gec_appointments.txt文件并发送给客户端。
 */
void handle_appointments(int client_fd, packet_t *pkg);

/* 
 * 处理预约挂号请求
 * 接收客户端提交的挂号信息并保存到系统。
 */
void handle_register(int client_fd, packet_t *pkg);

/* 
 * 获取医生列表
 * 根据科室返回医生信息列表。
 */
void handle_get_doctors(int client_fd, packet_t *pkg);

/* 
 * 获取医生排班信息
 * 返回医生的可挂号时间。
 */
void handle_get_schedule(int client_fd, packet_t *pkg);

/* 
 * 启动服务器主运行循环
 * 循环调用 accept 等待新连接，维护在线名单，并为每个新连接开启分离线程。
 */
void server_run(int server_fd, thread_pool_t *pool);

#endif

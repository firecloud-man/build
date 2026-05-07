#include <sys/types.h>
#include <sys/stat.h>
#include "client.h"
#include <libgen.h>

int g_server_fd = -1; // 初始化全局套接字

int client_connect(const char *ip, int port) {
    int ser_fd;
    struct sockaddr_in ser_addr;

    // 1. 创建 socket
    if ((ser_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket error");
        return -1;
    }

    // 2. 准备地址结构体
    memset(&ser_addr, 0, sizeof(ser_addr));
    ser_addr.sin_family = AF_INET;
    ser_addr.sin_port = htons(port);
    ser_addr.sin_addr.s_addr = inet_addr(ip);

    // 3. 连接服务器
    if (connect(ser_fd, (struct sockaddr *)&ser_addr, sizeof(ser_addr)) == -1) {
        perror("connect error");
        close(ser_fd);
        return -1;
    }

    printf("[Client] 成功连接到服务器 %s:%d\n", ip, port);
    return ser_fd;
}

void close_net(int ser_fd) {
    if (ser_fd >= 0) {
        close(ser_fd);
        printf("[Client] 连接已关闭。\n");
    }
}

int send_pkg(int ser_fd, packet_t *pkg) {
    int ret = write(ser_fd, pkg, sizeof(packet_t));
    if (ret == -1) {
        perror("send_pkg error");
    }
    return ret;
}

int upload_file(int ser_fd, const char *local_path) {
    // 1. 打开本地待上传的文件（只读模式）
    int fd = open(local_path, O_RDONLY);
    if (fd == -1) {
        perror("open local file error");
        return -1;
    }

    // 2. 获取文件的大小（字节数）
    // lseek(fd, 0, SEEK_END) 将偏移量移到末尾，返回的值就是文件总大小
    long fsize = lseek(fd, 0, SEEK_END);
    // 读完大小后，必须把偏移量重新拨回到文件开头，否则后面 read 读不到数据
    lseek(fd, 0, SEEK_SET); 

    // 3. 构造协议包头并发送
    packet_t pkg;
    memset(&pkg, 0, sizeof(pkg)); // 清空结构体，防止内存脏数据
    pkg.opt = OPT_UPLOAD;         // 设置操作类型为“上传”
    pkg.fsize = fsize;            // 告诉服务器：我要传多少字节
    
    // 提取纯文件名：例如输入 "/home/pi/test.txt" -> 提取出 "test.txt"
    // basename 会修改原字符串，所以先拷贝一份
    char path_copy[256];
    strncpy(path_copy, local_path, 256);
    strncpy(pkg.fname, basename(path_copy), 128);

    // 先把包头（136字节的结构体）发给服务器，让服务器做好接收准备
    if (send_pkg(ser_fd, &pkg) == -1) {
        close(fd);
        return -1;
    }

    // 4. 循环读取文件内容并发送到网络
    char buf[1024]; // 缓冲区，每次读取并发送 1KB
    int n;
    long total_sent = 0; // 用于统计已发送的字节，计算进度

    // read 从文件读数据，直到读到文件末尾（返回0）
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        // write 将读到的 n 个字节写入 Socket 发给服务器
        int ret = write(ser_fd, buf, n);
        if (ret == -1) {
            perror("write to socket error");
            close(fd);
            return -1;
        }
        total_sent += ret;
        // \r 表示回车，让进度条在同一行刷新显示
        printf("\r[Client] 正在上传: %ld/%ld 字节 (%.2f%%)", total_sent, fsize, (float)total_sent/fsize*100);
        fflush(stdout); // 强制刷新缓冲区，让进度立刻显示出来
    }

    printf("\n[Client] 上传完成: %s\n", pkg.fname);
    close(fd); // 关闭本地文件
    return 0;
}

int download_file(int ser_fd, const char *fname) {
    // 1. 准备请求包并发送
    packet_t pkg;
    memset(&pkg, 0, sizeof(pkg));
    pkg.opt = OPT_DOWNLOAD;
    strncpy(pkg.fname, fname, 128);

    if (send_pkg(ser_fd, &pkg) == -1) {
        return -1;
    }

    memset(&pkg, 0, sizeof(packet_t));

    // 2. 接收服务器的回应包头（确认文件是否存在及大小）
    if (read(ser_fd, &pkg, sizeof(packet_t)) <= 0) {
        perror("[Client] 读取服务器响应失败");
        return -1;
    }

    if (pkg.status == -1) {
        printf("[Client] 错误: 服务器上不存在文件 %s\n", fname);
        return -1;
    }

    long fsize = pkg.fsize;
    printf("[Client] 准备下载: %s (%ld 字节)\n", fname, fsize);

    // 3. 创建本地文件准备写入
    umask(0000);
    int fd = open(fname, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (fd == -1) {
        perror("[Client] 创建本地文件失败");
        return -1;
    }

    // 4. 循环接收数据
    char buf[1024];
    int n;
    long total_recv = 0;
    while (total_recv < fsize) {
        // 计算剩余需要接收的字节，防止多读
        size_t remaining = (size_t)(fsize - total_recv);
        size_t read_size = remaining > sizeof(buf) ? sizeof(buf) : remaining;
        
        n = read(ser_fd, buf, read_size);

        if (n <= 0) {
            perror("[Client] 接收数据中途断开");
            close(fd);
            return -1;
        }

        write(fd, buf, n); // 写入本地文件
        total_recv += n;
        printf("\r[Client] 正在下载: %ld/%ld 字节 (%.2f%%)", total_recv, fsize, (float)total_recv/fsize*100);
        fflush(stdout);
    }

    printf("\n[Client] 下载完成: %s\n", fname);
    close(fd);
    return 0;
}

int list_files(int ser_fd, const char *dir_path) {
    // 1. 构造并发送请求包
    packet_t pkg;
    memset(&pkg, 0, sizeof(pkg));
    pkg.opt = OPT_LIST;
    if (dir_path != NULL) {
        strncpy(pkg.fname, dir_path, 128); // 告诉服务器想看哪个目录
    }

    if (send_pkg(ser_fd, &pkg) == -1) {
        return -1;
    }

    // 2. 接收服务器的回执包头
    memset(&pkg, 0, sizeof(packet_t));
    if (read(ser_fd, &pkg, sizeof(packet_t)) <= 0) {
        perror("[Client] 读取列表包头失败");
        return -1;
    }

    if (pkg.status == -1) {
        printf("[Client] 错误: 远程目录不存在或无法读取。\n");
        return -1;
    }

    // 3. 接收具体的文件列表字符串内容
    if (pkg.fsize > 0) {
        char *list_buf = (char *)malloc(pkg.fsize + 1); // 申请内存接收
        if (list_buf == NULL) {
            perror("[Client] malloc error");
            return -1;
        }
        memset(list_buf, 0, pkg.fsize + 1);

        // 像接收文件一样接收字符串流
        long total_recv = 0;
        while (total_recv < pkg.fsize) {
            int n = read(ser_fd, list_buf + total_recv, pkg.fsize - total_recv);
            if (n <= 0) {
                perror("[Client] 接收列表内容中断");
                free(list_buf);
                return -1;
            }
            total_recv += n;
        }

        printf("\n========= 远程云盘目录 [%s] =========\n", dir_path ? dir_path : ".");
        printf("%s", list_buf);
        printf("========================================\n\n");
        
        free(list_buf); // 别忘了释放堆空间
    } else {
        printf("[Client] 提示: 远程目录为空。\n");
    }

    return 0;
}

// 请求天气数据
int request_weather(int ser_fd, char *buffer, size_t buffer_size) {
    packet_t pkg;
    memset(&pkg, 0, sizeof(pkg));
    pkg.opt = OPT_WEATHER;
    
    if (send_pkg(ser_fd, &pkg) == -1) {
        return -1;
    }
    
    // 接收响应包头
    memset(&pkg, 0, sizeof(packet_t));
    if (read(ser_fd, &pkg, sizeof(packet_t)) <= 0) {
        perror("[Client] 读取天气响应包头失败");
        return -1;
    }
    
    if (pkg.status == -1) {
        printf("[Client] 天气数据获取失败");
        return -1;
    }
    
    if (pkg.fsize <= 0) {
        buffer[0] = '\0';
        return 0;
    }
    
    // 确保缓冲区足够大
    if ((size_t)pkg.fsize >= buffer_size) {
        printf("[Client] 缓冲区太小，无法接收天气数据");
        return -1;
    }
    
    // 接收数据
    int total_recv = 0;
    while (total_recv < pkg.fsize) {
        int n = read(ser_fd, buffer + total_recv, pkg.fsize - total_recv);
        if (n <= 0) {
            perror("[Client] 接收天气数据中断");
            return -1;
        }
        total_recv += n;
    }
    buffer[total_recv] = '\0';
    printf("[Client] 收到天气数据: %s\n", buffer);
    return 0;
}

// 请求预约数据
int request_appointments(int ser_fd, char *buffer, size_t buffer_size) {
    packet_t pkg;
    memset(&pkg, 0, sizeof(pkg));
    pkg.opt = OPT_APPOINTMENTS;
    
    if (send_pkg(ser_fd, &pkg) == -1) {
        return -1;
    }
    
    // 接收响应包头
    memset(&pkg, 0, sizeof(packet_t));
    if (read(ser_fd, &pkg, sizeof(packet_t)) <= 0) {
        perror("[Client] 读取预约响应包头失败");
        return -1;
    }
    
    if (pkg.status == -1) {
        printf("[Client] 预约数据获取失败");
        return -1;
    }
    
    if (pkg.fsize <= 0) {
        buffer[0] = '\0';
        return 0;
    }
    
    // 确保缓冲区足够大
    if ((size_t)pkg.fsize >= buffer_size) {
        printf("[Client] 缓冲区太小，无法接收预约数据");
        return -1;
    }
    
    // 接收数据
    int total_recv = 0;
    while (total_recv < pkg.fsize) {
        int n = read(ser_fd, buffer + total_recv, pkg.fsize - total_recv);
        if (n <= 0) {
            perror("[Client] 接收预约数据中断");
            return -1;
        }
        total_recv += n;
    }
    buffer[total_recv] = '\0';
    printf("[Client] 收到预约数据，大小: %d 字节\n", total_recv);
    return 0;
}

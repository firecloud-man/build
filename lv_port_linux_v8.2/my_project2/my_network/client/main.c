#include "client.h"

int main(int argc, char *argv[]) {
    // 检查参数，期望格式: ./client <IP> <PORT>
    if (argc < 3) {
        printf("[Client] 用法: %s <IP> <PORT>\n", argv[0]);
        return -1;
    }

    const char *ip = argv[1];
    int port = atoi(argv[2]);

    // 1. 初始化并连接
    int ser_fd = init_net(ip, port);
    if (ser_fd == -1) {
        printf("[Client] 连接服务器失败。\n");
        return -1;
    }

    // 2. 连接成功后，开始测试功能
    printf("[Client] 已连接！准备进行功能测试...\n");
    
    // 测试 1: 上传文件
    // 这里我们尝试上传当前目录下的 client.c 文件
    printf("[Client] 正在测试上传功能...\n");
    if (upload_file(ser_fd, "upload_file.txt") == 0) {
        printf("[Client] 上传测试通过！\n");
    } else {
        printf("[Client] 上传测试失败。\n");
    }

    // 测试 2: 下载文件 (新增测试)
    printf("[Client] 正在测试下载功能...\n");
    // 这里我们尝试下载服务器目录下的 test_download.txt
    if (download_file(ser_fd, "test_download.txt") == 0) {
        printf("[Client] 下载测试通过！本地文件已创建。\n");
    } else {
        printf("[Client] 下载测试失败。\n");
    }

    // 测试 3: 获取目录列表 (新增测试)
    printf("[Client] 正在测试获取远程目录列表...\n");
    // 第一次测试当前目录 (.)
    if (list_files(ser_fd, ".") == 0) {
        printf("[Client] 获取列表测试通过！\n");
    } else {
        printf("[Client] 获取列表测试失败。\n");
    }

    // 测试 4: 发送退出指令
    printf("[Client] 正在发送退出指令...\n");
    packet_t exit_pkg;
    memset(&exit_pkg, 0, sizeof(exit_pkg));
    exit_pkg.opt = OPT_EXIT;

    if (send_pkg(ser_fd, &exit_pkg) > 0) {
        printf("[Client] 退出指令发送成功。\n");
    }

    // 3. 关闭网络连接
    close_net(ser_fd);

    return 0;
}

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// 操作码定义
#define OPT_UPLOAD         1
#define OPT_DOWNLOAD       2
#define OPT_LIST           3
#define OPT_EXIT           4
#define OPT_WEATHER        5      // 请求天气数据
#define OPT_APPOINTMENTS   6      // 请求预约数据
#define OPT_REGISTER       7      // 预约挂号
#define OPT_GET_DOCTORS    8      // 获取医生列表
#define OPT_GET_SCHEDULE   9      // 获取医生排班
#define OPT_LOGIN          10     // 用户登录报告
#define OPT_BROADCAST      11     // 全局广播消息

// 协议包头结构体 (136字节，与现有代码保持一致)
typedef struct {
    int32_t opt;           // 操作码
    int32_t status;        // 状态码，0成功，-1失败
    int64_t fsize;         // 数据大小（字节数）
    char fname[128];       // 文件名或附加信息
} packet_t;

#endif // PROTOCOL_H
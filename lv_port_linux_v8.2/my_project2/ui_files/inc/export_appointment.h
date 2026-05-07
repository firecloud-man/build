
#ifndef __EXPORT_APPOINTMENT_H
#define __EXPORT_APPOINTMENT_H

#include <stdio.h>
#include <stdarg.h>
#include "../inc/store_appointment.h"  // 包含 node_t 和 appointment_list
#include <errno.h>
/**
 * @brief 导出模式枚举
 */
typedef enum {
    EXPORT_MODE_OVERWRITE = 0,  // 清空文件，重新写入
    EXPORT_MODE_APPEND          // 追加到文件末尾
} export_mode_t;

int export_appointments_to_file(const char *filename, export_mode_t mode);

#endif // _EXPORT_APPOINTMENT_H
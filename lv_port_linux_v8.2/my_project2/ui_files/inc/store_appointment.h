#ifndef __STORE_APPOINTMENT_H
#define __STORE_APPOINTMENT_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list_head.h"

typedef struct Appointment_Details
{
    char patient_name[32];       // 姓名
    char id_number[19];          // 身份证号
    char department[24];         // 科室
    char doctor[24];             // 医生姓名
    char appointment_date[16];   // 预约日期：YYYY-MM-DD
    char appointment_time[16];   // 预约时段：上午/下午
    char registration_mode[16];  // 挂号方式：按医生挂号/按日期挂号/今日挂号
    char queue_number[8];        // 队列号：-1 表示未取号
    char ispaging_flag[2];       // 叫号标记：0/1
} Appointment_Details_t, *Appointment_Details_p;

typedef struct node
{
    Appointment_Details_t details;
    struct list_head list;
} node_t, *node_p;

void init_appointment_list(void);

int add_appointment(const char *name,
                    const char *id_num,
                    const char *department,
                    const char *doctor,
                    const char *date,
                    const char *time,
                    const char *mode);

node_p find_appointment(const char *name, const char *id_num);

int delete_appointment(const char *name, const char *id_num);

int delete_appointment_by_name(const char *name);

int modify_appointment(const char *name,
                       const char *id_num,
                       const char *new_department,
                       const char *new_doctor,
                       const char *new_date,
                       const char *new_time,
                       const char *new_mode,
                       const char *new_queue,
                       const char *new_ispaging_flag);

void destroy_appointment_list(void);

extern struct list_head appointment_list;
extern int que_num;

#endif

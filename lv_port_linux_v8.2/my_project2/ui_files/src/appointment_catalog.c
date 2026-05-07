#include "../inc/appointment_catalog.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct doctor_profile
{
    const char *department;
    const char *doctor;
    const char *intro;
    int morning_slots;
    int afternoon_slots;
} doctor_profile_t;

static const char *g_departments[] = {
    "眼科",
    "口腔科",
    "骨科",
    "儿科",
    "皮肤科"
};

static const doctor_profile_t g_doctor_profiles[] = {
    {"眼科", "扁鹊", "春秋战国时期名医，精通内外妇儿各科，被尊为医祖。", 20, 20},
    {"眼科", "孙思邈", "唐代医药学家，被誉为“药王”，著有《千金方》。", 15, 15},
    {"口腔科", "华佗", "东汉末年医学家，精通外科手术，发明了“麻沸散”。", 10, 10},
    {"口腔科", "张仲景", "东汉末年医学家，被尊为“医圣”，著有《伤寒杂病论》。", 12, 12},
    {"骨科", "李时珍", "明代医学家，著有《本草纲目》，对骨伤科亦有深厚造诣。", 18, 18},
    {"骨科", "皇甫谧", "西晋医学家，针灸鼻祖，精通经络骨骼。", 10, 10},
    {"儿科", "钱乙", "北宋医学家，被尊为“儿科之圣”，善治小儿疑难杂症。", 25, 25},
    {"儿科", "万全", "明代医学家，尤精儿科，主张保护小儿正气。", 20, 20},
    {"皮肤科", "吴瑭", "清代医学家，温病学派代表人物，对皮肤疮疡亦有良效。", 15, 15},
    {"皮肤科", "王清任", "清代医学家，强调气血辨证，对疑难皮肤病有独到见解。", 12, 12}
};


static void safe_copy(char *dest, size_t dest_size, const char *src)
{
    if (dest == NULL || dest_size == 0)
    {
        return;
    }

    if (src == NULL)
    {
        dest[0] = '\0';
        return;
    }

    snprintf(dest, dest_size, "%s", src);
}

static const doctor_profile_t *find_doctor_profile(const char *department, const char *doctor)
{
    size_t i;

    for (i = 0; i < sizeof(g_doctor_profiles) / sizeof(g_doctor_profiles[0]); ++i)
    {
        if (strcmp(g_doctor_profiles[i].department, department) == 0 && strcmp(g_doctor_profiles[i].doctor, doctor) == 0)
        {
            return &g_doctor_profiles[i];
        }
    }

    return NULL;
}

static void get_local_date_by_offset(int offset_days, char *buffer, size_t buffer_size)
{
    time_t now = time(NULL);
    time_t target_time = now + (time_t)offset_days * 24 * 3600;
    struct tm local_tm;

    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

#if defined(_WIN32)
    localtime_s(&local_tm, &target_time);
#else
    localtime_r(&target_time, &local_tm);
#endif
    strftime(buffer, buffer_size, "%Y-%m-%d", &local_tm);
}

int appointment_catalog_get_department_count(void)
{
    return (int)(sizeof(g_departments) / sizeof(g_departments[0]));
}

const char *appointment_catalog_get_department(int index)
{
    if (index < 0 || index >= appointment_catalog_get_department_count())
    {
        return NULL;
    }

    return g_departments[index];
}

int appointment_catalog_get_doctor_count(int dept_index)
{
    int count = 0;
    const char *department = appointment_catalog_get_department(dept_index);
    size_t i;

    if (department == NULL)
    {
        return 0;
    }

    for (i = 0; i < sizeof(g_doctor_profiles) / sizeof(g_doctor_profiles[0]); ++i)
    {
        if (strcmp(g_doctor_profiles[i].department, department) == 0)
        {
            ++count;
        }
    }

    return count;
}

const char *appointment_catalog_get_doctor(int dept_index, int doctor_index)
{
    const char *department = appointment_catalog_get_department(dept_index);
    int current_index = 0;
    size_t i;

    if (department == NULL || doctor_index < 0)
    {
        return NULL;
    }

    for (i = 0; i < sizeof(g_doctor_profiles) / sizeof(g_doctor_profiles[0]); ++i)
    {
        if (strcmp(g_doctor_profiles[i].department, department) == 0)
        {
            if (current_index == doctor_index)
            {
                return g_doctor_profiles[i].doctor;
            }
            ++current_index;
        }
    }

    return NULL;
}

const char *appointment_catalog_get_doctor_intro(const char *department, const char *doctor)
{
    const doctor_profile_t *profile = NULL;

    if (department == NULL || doctor == NULL)
    {
        return "请选择医生查看简介";
    }

    profile = find_doctor_profile(department, doctor);
    if (profile == NULL)
    {
        return "当前医生简介整理中";
    }

    return profile->intro;
}

void appointment_catalog_build_date_options(char *buffer, size_t buffer_size, int count)
{
    int i;
    char date_text[16];

    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

    buffer[0] = '\0';
    if (count <= 0)
    {
        return;
    }

    for (i = 0; i < count; ++i)
    {
        get_local_date_by_offset(i, date_text, sizeof(date_text));
        if (i > 0 && strlen(buffer) + 1 < buffer_size)
        {
            strncat(buffer, "\n", buffer_size - strlen(buffer) - 1);
        }
        if (strlen(buffer) + strlen(date_text) < buffer_size)
        {
            strncat(buffer, date_text, buffer_size - strlen(buffer) - 1);
        }
    }
}

void appointment_catalog_get_date_text(int index, char *buffer, size_t buffer_size)
{
    get_local_date_by_offset(index, buffer, buffer_size);
}

void appointment_catalog_get_today(char *buffer, size_t buffer_size)
{
    get_local_date_by_offset(0, buffer, buffer_size);
}

int appointment_catalog_get_total_slots(const char *department, const char *doctor, const char *period)
{
    const doctor_profile_t *profile = NULL;

    if (department == NULL || doctor == NULL || period == NULL)
    {
        return 0;
    }

    profile = find_doctor_profile(department, doctor);
    if (profile == NULL)
    {
        return 0;
    }

    if (strcmp(period, "下午") == 0)
    {
        return profile->afternoon_slots;
    }

    return profile->morning_slots;
}

int appointment_catalog_get_remaining_slots(const char *department, const char *doctor, const char *date, const char *period)
{
    int total_slots = appointment_catalog_get_total_slots(department, doctor, period);
    int booked_slots = 0;
    node_p entry;

    if (total_slots <= 0)
    {
        return 0;
    }

    list_for_each_entry(entry, &appointment_list, list)
    {
        if (strcmp(entry->details.department, department) == 0 &&
            strcmp(entry->details.doctor, doctor) == 0 &&
            strcmp(entry->details.appointment_time, period) == 0 &&
            strcmp(entry->details.appointment_date, date) == 0)
        {
            ++booked_slots;
        }
    }

    if (booked_slots >= total_slots)
    {
        return 0;
    }

    return total_slots - booked_slots;
}

void appointment_catalog_format_schedule_text(const char *date, const char *period, char *buffer, size_t buffer_size)
{
    const char *date_text = (date != NULL && date[0] != '\0') ? date : "未设日期";
    const char *period_text = (period != NULL && period[0] != '\0') ? period : "未设时段";

    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

    snprintf(buffer, buffer_size, "%s %s", date_text, period_text);
}

void appointment_catalog_format_result(const Appointment_Details_t *details, char *buffer, size_t buffer_size)
{
    const char *date_text;
    const char *mode_text;
    const char *queue_text;

    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

    if (details == NULL)
    {
        safe_copy(buffer, buffer_size, "预约结果暂不可用");
        return;
    }

    date_text = (details->appointment_date[0] != '\0') ? details->appointment_date : "未设日期";
    mode_text = (details->registration_mode[0] != '\0') ? details->registration_mode : "普通挂号";
    queue_text = (strcmp(details->queue_number, "-1") == 0) ? "待取号" : details->queue_number;

    snprintf(buffer, buffer_size,
             "%s\n%s\n%s %s %s\n挂号方式 %s\n当前号码 %s",
             details->patient_name,
             date_text,
             details->department,
             details->doctor,
             details->appointment_time,
             mode_text,
             queue_text);

}

void appointment_catalog_format_query_result(const Appointment_Details_t *details, char *buffer, size_t buffer_size)
{
    const char *queue_status;


    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

    if (details == NULL)
    {
        safe_copy(buffer, buffer_size, "未搜索到挂号");
        return;
    }

    queue_status = (strcmp(details->queue_number, "-1") == 0) ? "未取号" : details->queue_number;

    snprintf(buffer, buffer_size,
             "身份证号 %s\n科室 %s\n医生 %s\n时段 %s\n号码 %s",
             details->id_number,
             details->department,
             details->doctor,
             details->appointment_time,
             queue_status);


}

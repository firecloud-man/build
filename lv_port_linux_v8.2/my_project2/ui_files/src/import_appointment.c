#include "../inc/import_appointment.h"

extern int que_num;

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

    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

static void reset_record_cache(char *queue_number,
                               char *patient_name,
                               char *id_number,
                               char *department,
                               char *doctor,
                               char *appointment_date,
                               char *appointment_time,
                               char *registration_mode,
                               char *ispaging_flag)
{
    safe_copy(queue_number, 8, "-1");
    patient_name[0] = '\0';
    id_number[0] = '\0';
    department[0] = '\0';
    doctor[0] = '\0';
    appointment_date[0] = '\0';
    appointment_time[0] = '\0';
    safe_copy(registration_mode, 16, "按医生挂号");
    safe_copy(ispaging_flag, 2, "0");
}

static void append_cached_record(int *record_count,
                                 int *max_queue_num,
                                 const char *queue_number,
                                 const char *patient_name,
                                 const char *id_number,
                                 const char *department,
                                 const char *doctor,
                                 const char *appointment_date,
                                 const char *appointment_time,
                                 const char *registration_mode,
                                 const char *ispaging_flag)
{
    node_p node;
    int current_num;

    if (patient_name[0] == '\0')
    {
        return;
    }

    if (strcmp(queue_number, "-1") != 0)
    {
        current_num = atoi(queue_number);
        if (current_num > *max_queue_num)
        {
            *max_queue_num = current_num;
        }
    }

    if (add_appointment(patient_name, id_number, department, doctor, appointment_date, appointment_time, registration_mode) == 0)
    {
        node = find_appointment(patient_name, id_number);
        if (node != NULL)
        {
            safe_copy(node->details.queue_number, sizeof(node->details.queue_number), queue_number);
            safe_copy(node->details.ispaging_flag, sizeof(node->details.ispaging_flag), ispaging_flag);
        }
        ++(*record_count);
    }
}

int import_appointments_from_file(const char *filename)
{
    FILE *fp;
    unsigned char bom[3];
    char line[256];
    int record_count = 0;
    int max_queue_num = 0;
    char queue_number[8];
    char patient_name[32];
    char id_number[19];
    char department[24];
    char doctor[24];
    char appointment_date[16];
    char appointment_time[16];
    char registration_mode[16];
    char ispaging_flag[2];

    if (filename == NULL || strlen(filename) == 0)
    {
        return -1;
    }

    fp = fopen(filename, "r");
    if (fp == NULL)
    {
        printf("error: %d, %s\n", errno, strerror(errno));
        return -1;
    }

    destroy_appointment_list();
    init_appointment_list();
    reset_record_cache(queue_number, patient_name, id_number, department, doctor, appointment_date, appointment_time, registration_mode, ispaging_flag);

    if (fread(bom, 1, 3, fp) == 3)
    {
        if (!(bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF))
        {
            fseek(fp, 0, SEEK_SET);
        }
    }
    else
    {
        fseek(fp, 0, SEEK_SET);
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *equals;
        char *key;
        char *value;
        char *end;

        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0')
        {
            continue;
        }

        if (line[0] == '[' && strchr(line, ']') != NULL)
        {
            append_cached_record(&record_count, &max_queue_num, queue_number, patient_name, id_number, department, doctor, appointment_date, appointment_time, registration_mode, ispaging_flag);
            reset_record_cache(queue_number, patient_name, id_number, department, doctor, appointment_date, appointment_time, registration_mode, ispaging_flag);
            continue;
        }

        equals = strchr(line, '=');
        if (equals == NULL)
        {
            continue;
        }

        *equals = '\0';
        key = line;
        value = equals + 1;

        while (*key != '\0' && isspace((unsigned char)*key))
        {
            ++key;
        }
        end = key + strlen(key);
        while (end > key && isspace((unsigned char)*(end - 1)))
        {
            *(--end) = '\0';
        }

        while (*value != '\0' && isspace((unsigned char)*value))
        {
            ++value;
        }
        end = value + strlen(value);
        while (end > value && isspace((unsigned char)*(end - 1)))
        {
            *(--end) = '\0';
        }

        if (strcmp(key, "queue_number") == 0)
        {
            safe_copy(queue_number, sizeof(queue_number), value);
        }
        else if (strcmp(key, "patient_name") == 0)
        {
            safe_copy(patient_name, sizeof(patient_name), value);
        }
        else if (strcmp(key, "id_number") == 0)
        {
            safe_copy(id_number, sizeof(id_number), value);
        }
        else if (strcmp(key, "department") == 0)
        {
            safe_copy(department, sizeof(department), value);
        }
        else if (strcmp(key, "doctor") == 0)
        {
            safe_copy(doctor, sizeof(doctor), value);
        }
        else if (strcmp(key, "appointment_date") == 0)
        {
            safe_copy(appointment_date, sizeof(appointment_date), value);
        }
        else if (strcmp(key, "appointment_time") == 0)
        {
            safe_copy(appointment_time, sizeof(appointment_time), value);
        }
        else if (strcmp(key, "registration_mode") == 0)
        {
            safe_copy(registration_mode, sizeof(registration_mode), value);
        }
        else if (strcmp(key, "ispaging_flag") == 0)
        {
            safe_copy(ispaging_flag, sizeof(ispaging_flag), value);
        }
    }

    append_cached_record(&record_count, &max_queue_num, queue_number, patient_name, id_number, department, doctor, appointment_date, appointment_time, registration_mode, ispaging_flag);
    fclose(fp);

    que_num = max_queue_num;
    return record_count;
}

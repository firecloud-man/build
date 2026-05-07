#include "../inc/export_appointment.h"

static int safe_fprintf_line(FILE *fp, const char *format, ...)
{
    va_list args;
    int ret;

    if (fp == NULL)
    {
        return -1;
    }

    va_start(args, format);
    ret = vfprintf(fp, format, args);
    va_end(args);

    if (ret < 0)
    {
        return -1;
    }

    return (fputc('\n', fp) == EOF) ? -1 : 0;
}

int export_appointments_to_file(const char *filename, export_mode_t mode)
{
    char temp_filename[256];
    const char *fopen_mode;
    FILE *fp;
    node_p entry;
    int index = 1;

    if (filename == NULL || strlen(filename) == 0)
    {
        return -1;
    }

    snprintf(temp_filename, sizeof(temp_filename), "%s.gec_tmp", filename);
    fopen_mode = (mode == EXPORT_MODE_APPEND) ? "ab" : "wb";
    fp = fopen(temp_filename, fopen_mode);
    if (fp == NULL)
    {
        printf("error: %d, %s\n", errno, strerror(errno));
        return -1;
    }

    if (mode == EXPORT_MODE_OVERWRITE)
    {
        unsigned char bom[] = {0xEF, 0xBB, 0xBF};
        if (fwrite(bom, 1, 3, fp) != 3)
        {
            fclose(fp);
            remove(temp_filename);
            return -1;
        }
    }

    list_for_each_entry(entry, &appointment_list, list)
    {
        if (safe_fprintf_line(fp, "[%d]", index) != 0 ||
            safe_fprintf_line(fp, "queue_number = %s", entry->details.queue_number) != 0 ||
            safe_fprintf_line(fp, "patient_name = %s", entry->details.patient_name) != 0 ||
            safe_fprintf_line(fp, "id_number = %s", entry->details.id_number) != 0 ||
            safe_fprintf_line(fp, "department = %s", entry->details.department) != 0 ||
            safe_fprintf_line(fp, "doctor = %s", entry->details.doctor) != 0 ||
            safe_fprintf_line(fp, "appointment_date = %s", entry->details.appointment_date) != 0 ||
            safe_fprintf_line(fp, "appointment_time = %s", entry->details.appointment_time) != 0 ||
            safe_fprintf_line(fp, "registration_mode = %s", entry->details.registration_mode) != 0 ||
            safe_fprintf_line(fp, "ispaging_flag = %s", entry->details.ispaging_flag) != 0)
        {
            fclose(fp);
            remove(temp_filename);
            return -1;
        }

        if (entry->list.next != &appointment_list && fputc('\n', fp) == EOF)
        {
            fclose(fp);
            remove(temp_filename);
            return -1;
        }

        ++index;
    }

    if (fclose(fp) != 0)
    {
        remove(temp_filename);
        return -1;
    }

    if (remove(filename) != 0 && errno != ENOENT)
    {
        printf("remove error: %d, %s\n", errno, strerror(errno));
    }

    if (rename(temp_filename, filename) != 0)
    {
        printf("rename error: %d, %s\n", errno, strerror(errno));
        remove(temp_filename);
        return -1;
    }

    return 0;
}

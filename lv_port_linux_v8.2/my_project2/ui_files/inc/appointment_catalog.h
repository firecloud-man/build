#ifndef APPOINTMENT_CATALOG_H
#define APPOINTMENT_CATALOG_H

#include "store_appointment.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define APPOINTMENT_DATE_OPTION_COUNT 7

    int appointment_catalog_get_department_count(void);
    const char *appointment_catalog_get_department(int index);
    int appointment_catalog_get_doctor_count(int dept_index);
    const char *appointment_catalog_get_doctor(int dept_index, int doctor_index);
    const char *appointment_catalog_get_doctor_intro(const char *department, const char *doctor);

    void appointment_catalog_build_date_options(char *buffer, size_t buffer_size, int count);
    void appointment_catalog_get_date_text(int index, char *buffer, size_t buffer_size);
    void appointment_catalog_get_today(char *buffer, size_t buffer_size);

    int appointment_catalog_get_total_slots(const char *department, const char *doctor, const char *period);
    int appointment_catalog_get_remaining_slots(const char *department, const char *doctor, const char *date, const char *period);

    void appointment_catalog_format_schedule_text(const char *date, const char *period, char *buffer, size_t buffer_size);
    void appointment_catalog_format_result(const Appointment_Details_t *details, char *buffer, size_t buffer_size);
    void appointment_catalog_format_query_result(const Appointment_Details_t *details, char *buffer, size_t buffer_size);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

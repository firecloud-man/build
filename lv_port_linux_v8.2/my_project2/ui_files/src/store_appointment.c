#include "../inc/store_appointment.h"

struct list_head appointment_list;
int que_num = 0;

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

static node_p create_node(const char *name,
                          const char *id_num,
                          const char *department,
                          const char *doctor,
                          const char *date,
                          const char *time,
                          const char *mode)
{
    node_p new_node = (node_p)malloc(sizeof(node_t));
    if (new_node == NULL)
    {
        return NULL;
    }

    memset(new_node, 0, sizeof(node_t));
    safe_copy(new_node->details.patient_name, sizeof(new_node->details.patient_name), name);
    safe_copy(new_node->details.id_number, sizeof(new_node->details.id_number), id_num);
    safe_copy(new_node->details.department, sizeof(new_node->details.department), department);
    safe_copy(new_node->details.doctor, sizeof(new_node->details.doctor), doctor);
    safe_copy(new_node->details.appointment_date, sizeof(new_node->details.appointment_date), date);
    safe_copy(new_node->details.appointment_time, sizeof(new_node->details.appointment_time), time);
    safe_copy(new_node->details.registration_mode, sizeof(new_node->details.registration_mode), mode);
    safe_copy(new_node->details.queue_number, sizeof(new_node->details.queue_number), "-1");
    safe_copy(new_node->details.ispaging_flag, sizeof(new_node->details.ispaging_flag), "0");

    return new_node;
}

static int compare_queue(const char *a, const char *b)
{
    int num_a;
    int num_b;

    if (strcmp(a, "-1") == 0 && strcmp(b, "-1") == 0)
    {
        return 0;
    }
    if (strcmp(a, "-1") == 0)
    {
        return 1;
    }
    if (strcmp(b, "-1") == 0)
    {
        return -1;
    }

    num_a = atoi(a);
    num_b = atoi(b);
    if (num_a < num_b)
    {
        return -1;
    }
    if (num_a > num_b)
    {
        return 1;
    }
    return 0;
}

static struct list_head *find_insert_position(const char *new_queue)
{
    struct list_head *pos;
    node_p entry;

    list_for_each(pos, &appointment_list)
    {
        entry = list_entry(pos, node_t, list);
        if (compare_queue(new_queue, entry->details.queue_number) < 0)
        {
            return pos;
        }
    }

    return NULL;
}

void init_appointment_list(void)
{
    INIT_LIST_HEAD(&appointment_list);
}

int add_appointment(const char *name,
                    const char *id_num,
                    const char *department,
                    const char *doctor,
                    const char *date,
                    const char *time,
                    const char *mode)
{
    node_p new_node;
    struct list_head *insert_pos;

    if (name == NULL || id_num == NULL || department == NULL || doctor == NULL || time == NULL)
    {
        return -1;
    }

    new_node = create_node(name, id_num, department, doctor, date, time, mode);
    if (new_node == NULL)
    {
        return -1;
    }

    insert_pos = find_insert_position(new_node->details.queue_number);
    if (insert_pos != NULL)
    {
        __list_add(&new_node->list, insert_pos->prev, insert_pos);
    }
    else
    {
        list_add_tail(&new_node->list, &appointment_list);
    }

    // 服务器交互打印：体现挂号业务交互
    printf("\n[Server Interaction] Received New Appointment Request:\n");
    printf("  - Patient: %s\n", name);
    printf("  - ID: %s\n", id_num);
    printf("  - Department: %s\n", department);
    printf("  - Doctor: %s\n", doctor);
    printf("  - Date: %s\n", date);
    printf("  - Time: %s\n", time);
    printf("  - Mode: %s\n", mode);
    printf("[Server Interaction] Appointment successfully added to database.\n");

    return 0;
}

node_p find_appointment(const char *name, const char *id_num)
{
    node_p entry;

    if (name == NULL || id_num == NULL)
    {
        return NULL;
    }

    list_for_each_entry(entry, &appointment_list, list)
    {
        if (strcmp(entry->details.patient_name, name) == 0 && strcmp(entry->details.id_number, id_num) == 0)
        {
            return entry;
        }
    }

    return NULL;
}

int delete_appointment(const char *name, const char *id_num)
{
    struct list_head *pos;
    struct list_head *tmp;
    node_p entry;

    if (name == NULL || id_num == NULL)
    {
        return -1;
    }

    list_for_each_safe(pos, tmp, &appointment_list)
    {
        entry = list_entry(pos, node_t, list);
        if (strcmp(entry->details.patient_name, name) == 0 && strcmp(entry->details.id_number, id_num) == 0)
        {
            list_del(pos);
            free(entry);
            return 0;
        }
    }

    return -1;
}

int delete_appointment_by_name(const char *name)
{
    struct list_head *pos, *tmp;
    node_p entry;
    int count = 0;

    if (name == NULL)
    {
        return -1;
    }

    list_for_each_safe(pos, tmp, &appointment_list)
    {
        entry = list_entry(pos, node_t, list);
        if (strcmp(entry->details.patient_name, name) == 0)
        {
            list_del(pos);
            free(entry);
            count++;
        }
    }

    return (count > 0) ? 0 : -1;
}

int modify_appointment(const char *name,
                       const char *id_num,
                       const char *new_department,
                       const char *new_doctor,
                       const char *new_date,
                       const char *new_time,
                       const char *new_mode,
                       const char *new_queue,
                       const char *new_ispaging_flag)
{
    node_p node = find_appointment(name, id_num);
    struct list_head *insert_pos;

    if (node == NULL)
    {
        return -1;
    }

    if (new_queue != NULL && strcmp(new_queue, node->details.queue_number) != 0)
    {
        list_del(&node->list);
        safe_copy(node->details.queue_number, sizeof(node->details.queue_number), new_queue);

        insert_pos = find_insert_position(node->details.queue_number);
        if (insert_pos != NULL)
        {
            __list_add(&node->list, insert_pos->prev, insert_pos);
        }
        else
        {
            list_add_tail(&node->list, &appointment_list);
        }
    }

    if (new_department != NULL)
    {
        safe_copy(node->details.department, sizeof(node->details.department), new_department);
    }
    if (new_doctor != NULL)
    {
        safe_copy(node->details.doctor, sizeof(node->details.doctor), new_doctor);
    }
    if (new_date != NULL)
    {
        safe_copy(node->details.appointment_date, sizeof(node->details.appointment_date), new_date);
    }
    if (new_time != NULL)
    {
        safe_copy(node->details.appointment_time, sizeof(node->details.appointment_time), new_time);
    }
    if (new_mode != NULL)
    {
        safe_copy(node->details.registration_mode, sizeof(node->details.registration_mode), new_mode);
    }
    if (new_ispaging_flag != NULL)
    {
        safe_copy(node->details.ispaging_flag, sizeof(node->details.ispaging_flag), new_ispaging_flag);
    }

    // 服务器交互打印：体现修改业务交互
    printf("\n[Server Interaction] Received Modification Request for Patient: %s\n", name);
    printf("  - Updated Department: %s\n", node->details.department);
    printf("  - Updated Doctor: %s\n", node->details.doctor);
    printf("  - Updated Date: %s\n", node->details.appointment_date);
    printf("  - Updated Time: %s\n", node->details.appointment_time);
    printf("[Server Interaction] Database record updated successfully.\n");

    return 0;
}

void destroy_appointment_list(void)
{
    struct list_head *pos;
    struct list_head *tmp;
    node_p entry;

    list_for_each_safe(pos, tmp, &appointment_list)
    {
        entry = list_entry(pos, node_t, list);
        list_del(pos);
        free(entry);
    }
}

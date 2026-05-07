#include "../ui.h"

lv_obj_t *ui_zizhuchaxun = NULL;
lv_obj_t *ui_waiting_table = NULL;
lv_obj_t *ui_Image99 = NULL;

static lv_obj_t *ui_QueryTabView = NULL;
static lv_obj_t *ui_QueryName = NULL;
static lv_obj_t *ui_QueryId = NULL;
static lv_obj_t *ui_QueryKeyboard = NULL;
static lv_obj_t *ui_QueryResultLabel = NULL;
static lv_obj_t *ui_QueryHintLabel = NULL;
static lv_obj_t *ui_QueryButton = NULL;
static lv_obj_t *ui_PickupButton = NULL;
static lv_obj_t *ui_CancelButton = NULL;
static lv_timer_t *g_waiting_timer = NULL;
static char g_query_name[32];
static char g_query_id[19];

static void timer_refresh_cb(lv_timer_t *timer);

static void set_query_hint(const char *text, lv_color_t color)
{
    if (ui_QueryHintLabel == NULL)
    {
        return;
    }

    lv_label_set_text(ui_QueryHintLabel, text != NULL ? text : "");
    lv_obj_set_style_text_color(ui_QueryHintLabel, color, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static void show_query_result(node_p node)
{
    char result_text[320];
    if (ui_QueryResultLabel == NULL)
    {
        return;
    }

    if (node == NULL)
    {
        lv_obj_set_style_text_font(ui_QueryResultLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_QueryResultLabel, "未搜索到挂号");
        return;
    }

    appointment_catalog_format_query_result((const Appointment_Details_t *)node, result_text, sizeof(result_text));
    lv_obj_set_style_text_font(ui_QueryResultLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_QueryResultLabel, result_text);
}

void ui_event_Image99(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_Home_screen_init);
    }
}

static void refresh_waiting_table(void)
{
    int current_row_cnt;
    node_p entry;
    int row = 1;

    if (ui_waiting_table == NULL)
    {
        return;
    }

    current_row_cnt = lv_table_get_row_cnt(ui_waiting_table);
    list_for_each_entry(entry, &appointment_list, list)
    {
        char schedule_text[40];
        if (strcmp(entry->details.queue_number, "-1") == 0)
        {
            break;
        }

        if (row >= current_row_cnt)
        {
            lv_table_set_row_cnt(ui_waiting_table, row + 1);
            current_row_cnt = row + 1;
        }

        if (strcmp(entry->details.ispaging_flag, "1") == 0)
        {
            modify_appointment(entry->details.patient_name, entry->details.id_number, NULL, NULL, NULL, NULL, NULL, NULL, "0");
            export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
            export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
        }

        appointment_catalog_format_schedule_text(entry->details.appointment_date, entry->details.appointment_time, schedule_text, sizeof(schedule_text));
        lv_table_set_cell_value(ui_waiting_table, row, 0, entry->details.queue_number);
        lv_table_set_cell_value(ui_waiting_table, row, 1, entry->details.patient_name);
        lv_table_set_cell_value(ui_waiting_table, row, 2, entry->details.department);
        lv_table_set_cell_value(ui_waiting_table, row, 3, entry->details.doctor);
        lv_table_set_cell_value(ui_waiting_table, row, 4, schedule_text);
        ++row;
        if (row >= 20)
        {
            break;
        }
    }

    lv_table_set_row_cnt(ui_waiting_table, row);
}

static void draw_part_event_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    lv_obj_draw_part_dsc_t *dsc = lv_event_get_draw_part_dsc(e);
    if (dsc->part == LV_PART_ITEMS)
    {
        uint32_t row = dsc->id / lv_table_get_col_cnt(obj);
        if (row == 0)
        {
            dsc->label_dsc->color = lv_color_white();
            dsc->label_dsc->font = &HYZH;
            dsc->rect_dsc->bg_color = lv_color_hex(0x3498DB);
            dsc->rect_dsc->bg_opa = LV_OPA_COVER;
        }
    }
}

static void reload_waiting_data(void)
{
    import_appointments_from_file("../../data/appointments.txt");
    refresh_waiting_table();
}

static node_p find_query_target(void)
{
    import_appointments_from_file("../../data/appointments.txt");
    return find_appointment(g_query_name, g_query_id);
}

void ui_event_QueryName(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);
    if (code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_QueryKeyboard, ui_QueryName);
        _ui_flag_modify(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(g_query_name, sizeof(g_query_name), "%s", lv_textarea_get_text(target));
    }
}

void ui_event_QueryId(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);
    if (code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_QueryKeyboard, ui_QueryId);
        _ui_flag_modify(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(g_query_id, sizeof(g_query_id), "%s", lv_textarea_get_text(target));
    }
}

void ui_event_QueryKeyboard(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CANCEL || code == LV_EVENT_READY)
    {
        _ui_flag_modify(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
}

void ui_event_QueryButton(lv_event_t *e)
{
    node_p node;
    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }

    if (strlen(g_query_name) == 0)
    {
        set_query_hint("请输入姓名再查询", lv_color_hex(0xD44F4F));
        return;
    }
    if (!isValidIDCard(g_query_id))
    {
        set_query_hint("请输入有效身份证号再查询", lv_color_hex(0xD44F4F));
        return;
    }

    node = find_query_target();
    show_query_result(node);
    if (node == NULL)
    {
        set_query_hint("未查到预约记录请先完成挂号", lv_color_hex(0xD44F4F));
    }
    else
    {
        set_query_hint("已显示当前预约", lv_color_hex(0x1E9E61));
    }
    refresh_waiting_table();
}

void ui_event_PickupButton(lv_event_t *e)
{
    node_p node;
    char queue_buf[8];

    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }

    node = find_query_target();
    if (node == NULL)
    {
        set_query_hint("未查到可取号预约", lv_color_hex(0xD44F4F));
        show_query_result(NULL);
        return;
    }

    if (strcmp(node->details.queue_number, "-1") != 0)
    {
        set_query_hint("您已取号直接显示号码", lv_color_hex(0x24478F));
    }
    else
    {
        snprintf(queue_buf, sizeof(queue_buf), "%03d", ++que_num);
        modify_appointment(node->details.patient_name, node->details.id_number, NULL, NULL, NULL, NULL, NULL, queue_buf, NULL);
        export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
        export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
        node = find_query_target();
        set_query_hint("取号成功已跳转结果页", lv_color_hex(0x1E9E61));
    }

    if (ui_yuyuequhao2 == NULL)
    {
        ui_yuyuequhao2_screen_init();
    }
    lv_label_set_text(ui_Label23, node->details.queue_number);
    _ui_screen_change(&ui_yuyuequhao2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyuequhao2_screen_init);
}

void ui_event_CancelButton(lv_event_t *e)
{
    node_p node;

    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }

    node = find_query_target();
    if (node == NULL)
    {
        set_query_hint("未查到可取消预约", lv_color_hex(0xD44F4F));
        show_query_result(NULL);
        return;
    }

    if (strcmp(node->details.queue_number, "-1") != 0)
    {
        set_query_hint("已取号预约请前往窗口处理", lv_color_hex(0xD44F4F));
        show_query_result(node);
        return;
    }

    delete_appointment(node->details.patient_name, node->details.id_number);
    export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
    export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
    show_query_result(NULL);
    set_query_hint("预约已取消", lv_color_hex(0x1E9E61));
    reload_waiting_data();
}

static void zizhuchaxun_screen_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_SCREEN_LOADED)
    {
        reload_waiting_data();
        if (g_waiting_timer == NULL)
        {
            g_waiting_timer = lv_timer_create(timer_refresh_cb, 5000, NULL);
        }
    }
    else if (code == LV_EVENT_SCREEN_UNLOADED)
    {
        if (g_waiting_timer != NULL)
        {
            lv_timer_del(g_waiting_timer);
            g_waiting_timer = NULL;
        }
    }
}

void ui_zizhuchaxun_screen_init(void)
{
    lv_obj_t *queue_tab;
    lv_obj_t *query_tab;
    lv_obj_t *title;

    ui_zizhuchaxun = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_zizhuchaxun, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_zizhuchaxun, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_zizhuchaxun, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_zizhuchaxun, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_zizhuchaxun, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_zizhuchaxun, zizhuchaxun_screen_event_cb, LV_EVENT_SCREEN_LOADED, NULL);
    lv_obj_add_event_cb(ui_zizhuchaxun, zizhuchaxun_screen_event_cb, LV_EVENT_SCREEN_UNLOADED, NULL);

    ui_Image99 = lv_img_create(ui_zizhuchaxun);
    lv_img_set_src(ui_Image99, &ui_img_back_png);
    lv_obj_set_width(ui_Image99, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image99, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Image99, -365);
    lv_obj_set_y(ui_Image99, -206);
    lv_obj_set_align(ui_Image99, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image99, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(ui_Image99, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(ui_Image99, ui_event_Image99, LV_EVENT_ALL, NULL);

    title = lv_label_create(ui_zizhuchaxun);
    lv_label_set_text(title, "自助查询与排队公示");
    lv_obj_set_style_text_font(title, ui_font_title_freetype, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 16);

    ui_QueryTabView = lv_tabview_create(ui_zizhuchaxun, LV_DIR_TOP, 42);
    lv_obj_set_size(ui_QueryTabView, 700, 372);
    lv_obj_align(ui_QueryTabView, LV_ALIGN_CENTER, 0, 18);
    lv_obj_set_style_text_font(lv_tabview_get_tab_btns(ui_QueryTabView), &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    queue_tab = lv_tabview_add_tab(ui_QueryTabView, "排队公示");
    query_tab = lv_tabview_add_tab(ui_QueryTabView, "个人查询");

    ui_waiting_table = lv_table_create(queue_tab);
    lv_obj_set_size(ui_waiting_table, 650, 286);
    lv_obj_align(ui_waiting_table, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_bg_color(ui_waiting_table, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_waiting_table, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_waiting_table, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_waiting_table, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_waiting_table, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_waiting_table, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_scroll_dir(ui_waiting_table, LV_DIR_VER);
    lv_obj_add_flag(ui_waiting_table, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(ui_waiting_table, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_scrollbar_mode(ui_waiting_table, LV_SCROLLBAR_MODE_AUTO);
    lv_table_set_col_cnt(ui_waiting_table, 5);
    lv_table_set_col_width(ui_waiting_table, 0, 90);
    lv_table_set_col_width(ui_waiting_table, 1, 110);
    lv_table_set_col_width(ui_waiting_table, 2, 110);
    lv_table_set_col_width(ui_waiting_table, 3, 120);
    lv_table_set_col_width(ui_waiting_table, 4, 210);
    lv_table_set_cell_value(ui_waiting_table, 0, 0, "号码");
    lv_table_set_cell_value(ui_waiting_table, 0, 1, "姓名");
    lv_table_set_cell_value(ui_waiting_table, 0, 2, "科室");
    lv_table_set_cell_value(ui_waiting_table, 0, 3, "医生");
    lv_table_set_cell_value(ui_waiting_table, 0, 4, "时段");
    lv_obj_set_style_text_font(ui_waiting_table, &HYZH, LV_PART_ITEMS);
    lv_obj_set_style_text_color(ui_waiting_table, lv_color_hex(0x2C3E50), LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(ui_waiting_table, 12, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(ui_waiting_table, 4, LV_PART_ITEMS);
    lv_obj_set_style_text_align(ui_waiting_table, LV_TEXT_ALIGN_CENTER, LV_PART_ITEMS);
    lv_obj_add_event_cb(ui_waiting_table, draw_part_event_cb, LV_EVENT_DRAW_PART_BEGIN, NULL);

    ui_QueryName = lv_textarea_create(query_tab);
    lv_obj_set_width(ui_QueryName, 260);
    lv_obj_align(ui_QueryName, LV_ALIGN_TOP_LEFT, 24, 22);
    lv_textarea_set_placeholder_text(ui_QueryName, "请输入姓名");
    lv_textarea_set_max_length(ui_QueryName, 24);
    lv_textarea_set_one_line(ui_QueryName, true);
    lv_obj_set_style_text_font(ui_QueryName, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_QueryName, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);

    ui_QueryId = lv_textarea_create(query_tab);
    lv_obj_set_width(ui_QueryId, 260);
    lv_obj_align_to(ui_QueryId, ui_QueryName, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 18);
    lv_textarea_set_placeholder_text(ui_QueryId, "身份证号");
    lv_textarea_set_max_length(ui_QueryId, 18);
    lv_textarea_set_accepted_chars(ui_QueryId, "0123456789Xx");
    lv_textarea_set_one_line(ui_QueryId, true);
    lv_obj_set_style_text_font(ui_QueryId, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_QueryId, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);

    ui_QueryButton = lv_btn_create(query_tab);
    lv_obj_set_size(ui_QueryButton, 100, 42);
    lv_obj_align_to(ui_QueryButton, ui_QueryId, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 18);
    ui_PickupButton = lv_btn_create(query_tab);
    lv_obj_set_size(ui_PickupButton, 100, 42);
    lv_obj_align_to(ui_PickupButton, ui_QueryButton, LV_ALIGN_OUT_RIGHT_MID, 12, 0);
    ui_CancelButton = lv_btn_create(query_tab);
    lv_obj_set_size(ui_CancelButton, 112, 42);
    lv_obj_align_to(ui_CancelButton, ui_PickupButton, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    lv_obj_t *query_text = lv_label_create(ui_QueryButton);
    lv_obj_center(query_text);
    lv_label_set_text(query_text, "查询预约");
    lv_obj_set_style_text_font(query_text, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *pickup_text = lv_label_create(ui_PickupButton);
    lv_obj_center(pickup_text);
    lv_label_set_text(pickup_text, "直接取号");
    lv_obj_set_style_text_font(pickup_text, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *cancel_text = lv_label_create(ui_CancelButton);
    lv_obj_center(cancel_text);
    lv_label_set_text(cancel_text, "取消预约");
    lv_obj_set_style_text_font(cancel_text, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_QueryHintLabel = lv_label_create(query_tab);
    lv_obj_set_width(ui_QueryHintLabel, 300);
    lv_obj_align_to(ui_QueryHintLabel, ui_QueryButton, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 12);
    lv_label_set_long_mode(ui_QueryHintLabel, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui_QueryHintLabel, "可查询预约也可直接取号取消预约");
    lv_obj_set_style_text_font(ui_QueryHintLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_QueryHintLabel, lv_color_hex(0x24478F), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_QueryResultLabel = lv_label_create(query_tab);
    lv_obj_set_width(ui_QueryResultLabel, 290);
    lv_obj_align(ui_QueryResultLabel, LV_ALIGN_TOP_RIGHT, -18, 22);
    lv_label_set_long_mode(ui_QueryResultLabel, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui_QueryResultLabel, "请输入姓名和身份证号后可查询");
    lv_obj_set_style_text_font(ui_QueryResultLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_QueryResultLabel, lv_color_hex(0x2C3E50), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_QueryKeyboard = lv_100ask_pinyin_ime_create(query_tab);
    lv_obj_set_width(ui_QueryKeyboard, 700);
    lv_obj_set_height(ui_QueryKeyboard, 200);
    lv_obj_align(ui_QueryKeyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(ui_QueryKeyboard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_QueryKeyboard, LV_OBJ_FLAG_CLICK_FOCUSABLE); // 避免干扰输入框聚焦

    lv_obj_add_event_cb(ui_QueryName, ui_event_QueryName, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_QueryId, ui_event_QueryId, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_QueryKeyboard, ui_event_QueryKeyboard, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_QueryButton, ui_event_QueryButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_PickupButton, ui_event_PickupButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_CancelButton, ui_event_CancelButton, LV_EVENT_ALL, NULL);

    g_query_name[0] = '\0';
    g_query_id[0] = '\0';
    reload_waiting_data();
}

static void timer_refresh_cb(lv_timer_t *timer)
{
    (void)timer;
    reload_waiting_data();
}

void ui_zizhuchaxun_screen_destroy(void)
{
    if (g_waiting_timer != NULL)
    {
        lv_timer_del(g_waiting_timer);
        g_waiting_timer = NULL;
    }

    if (ui_zizhuchaxun)
        lv_obj_del(ui_zizhuchaxun);

    ui_zizhuchaxun = NULL;
    ui_waiting_table = NULL;
    ui_Image99 = NULL;
    ui_QueryTabView = NULL;
    ui_QueryName = NULL;
    ui_QueryId = NULL;
    ui_QueryKeyboard = NULL;
    ui_QueryResultLabel = NULL;
    ui_QueryHintLabel = NULL;
    ui_QueryButton = NULL;
    ui_PickupButton = NULL;
    ui_CancelButton = NULL;
}

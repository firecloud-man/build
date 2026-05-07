#include "../ui.h"
#include "../my_network/client/client.h"
#include "../../../../cJSON.h"

lv_obj_t *ui_yuyueguahao2 = NULL;
lv_obj_t *ui_Image9 = NULL;
lv_obj_t *ui_Label14 = NULL;
lv_obj_t *ui_Panel2 = NULL;
lv_obj_t *ui_Label13 = NULL;
lv_obj_t *ui_Label15 = NULL;
lv_obj_t *ui_TimeDropsown = NULL;
lv_obj_t *ui_DoctorDropsown = NULL;
lv_obj_t *ui_Button3 = NULL;
lv_obj_t *ui_Label16 = NULL;
lv_obj_t *ui_DepartmentDropdown = NULL;
lv_obj_t *ui_ModeDropdown = NULL;
lv_obj_t *ui_DateDropdown = NULL;
lv_obj_t *ui_ViewDoctorButton = NULL;

static lv_obj_t *ui_ModeLabel = NULL;
static lv_obj_t *ui_DateLabel = NULL;
static lv_obj_t *ui_RemainingLabel = NULL;
static lv_obj_t *ui_RemainingValue = NULL;
static lv_obj_t *ui_FormHintLabel = NULL;

static int g_force_today_mode = 0;
static char g_date_options[160];
static char g_doctor_options[160];
static char doctor_txt[24];
static char appointment_time_txt[16];
static char department_txt[24];
static char appointment_date_txt[16];
static char registration_mode_txt[16];

static const char *time_options[] = {"上午", "下午"};
static const char *mode_options[] = {"按医生挂号", "按日期挂号", "今日挂号"};

void ui_yuyueguahao2_set_force_today_mode(int enable)
{
    g_force_today_mode = enable;
}

static void set_form_hint(const char *text, lv_color_t color)
{
    if (ui_FormHintLabel == NULL)
    {
        return;
    }

    lv_label_set_text(ui_FormHintLabel, text != NULL ? text : "");
    lv_obj_set_style_text_color(ui_FormHintLabel, color, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static void rebuild_doctor_dropdown(int dept_index)
{
    int doctor_count = appointment_catalog_get_doctor_count(dept_index);
    int i;

    g_doctor_options[0] = '\0';
    for (i = 0; i < doctor_count; ++i)
    {
        const char *doctor_name = appointment_catalog_get_doctor(dept_index, i);
        if (doctor_name == NULL)
        {
            continue;
        }

        if (g_doctor_options[0] != '\0')
        {
            strncat(g_doctor_options, "\n", sizeof(g_doctor_options) - strlen(g_doctor_options) - 1);
        }
        strncat(g_doctor_options, doctor_name, sizeof(g_doctor_options) - strlen(g_doctor_options) - 1);
    }

    if (g_doctor_options[0] == '\0')
    {
        snprintf(g_doctor_options, sizeof(g_doctor_options), "暂无医生");
    }

    lv_dropdown_set_options(ui_DoctorDropsown, g_doctor_options);
    lv_dropdown_set_selected(ui_DoctorDropsown, 0);
}

static void update_selection_cache(void)
{
    int dept_index = lv_dropdown_get_selected(ui_DepartmentDropdown);
    int doctor_index = lv_dropdown_get_selected(ui_DoctorDropsown);
    int time_index = lv_dropdown_get_selected(ui_TimeDropsown);
    int mode_index = lv_dropdown_get_selected(ui_ModeDropdown);

    snprintf(department_txt, sizeof(department_txt), "%s", appointment_catalog_get_department(dept_index));
    snprintf(doctor_txt, sizeof(doctor_txt), "%s", appointment_catalog_get_doctor(dept_index, doctor_index));
    snprintf(appointment_time_txt, sizeof(appointment_time_txt), "%s", time_options[time_index]);
    appointment_catalog_get_date_text(lv_dropdown_get_selected(ui_DateDropdown), appointment_date_txt, sizeof(appointment_date_txt));
    snprintf(registration_mode_txt, sizeof(registration_mode_txt), "%s", mode_options[mode_index]);
}

static void refresh_doctor_info(void)
{
    int remaining_slots;

    update_selection_cache();
    remaining_slots = appointment_catalog_get_remaining_slots(department_txt, doctor_txt, appointment_date_txt, appointment_time_txt);

    if (ui_RemainingValue != NULL)
    {
        char remaining_text[64];
        snprintf(remaining_text, sizeof(remaining_text), "%d/%d", remaining_slots,
                 appointment_catalog_get_total_slots(department_txt, doctor_txt, appointment_time_txt));
        lv_label_set_text(ui_RemainingValue, remaining_text);
        lv_obj_set_style_text_color(ui_RemainingValue,
                                    remaining_slots > 0 ? lv_color_hex(0x1E9E61) : lv_color_hex(0xD44F4F),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    if (ui_ModeDropdown != NULL)
    {
        if (lv_dropdown_get_selected(ui_ModeDropdown) == 2)
        {
            set_form_hint("已切换为今日挂号", lv_color_hex(0x24478F));
        }
        else if (lv_dropdown_get_selected(ui_ModeDropdown) == 1)
        {
            set_form_hint("已切换为日期挂号", lv_color_hex(0x24478F));
        }
        else
        {
            set_form_hint("已切换为按医生挂号", lv_color_hex(0x24478F));
        }
    }
}

static void reset_page_defaults(void)
{
    appointment_catalog_build_date_options(g_date_options, sizeof(g_date_options), APPOINTMENT_DATE_OPTION_COUNT);
    lv_dropdown_set_options(ui_DateDropdown, g_date_options);
    lv_dropdown_set_selected(ui_DepartmentDropdown, 0);
    rebuild_doctor_dropdown(0);
    lv_dropdown_set_selected(ui_TimeDropsown, 0);
    lv_dropdown_set_selected(ui_DateDropdown, 0);
    lv_dropdown_set_selected(ui_ModeDropdown, g_force_today_mode ? 2 : 0);
    refresh_doctor_info();
}

static int appointment_selection_changed(node_p existing)
{
    if (existing == NULL)
    {
        return 1;
    }

    return strcmp(existing->details.department, department_txt) != 0 ||
           strcmp(existing->details.doctor, doctor_txt) != 0 ||
           strcmp(existing->details.appointment_date, appointment_date_txt) != 0 ||
           strcmp(existing->details.appointment_time, appointment_time_txt) != 0 ||
           strcmp(existing->details.registration_mode, registration_mode_txt) != 0;
}

static void yuyueguahao2_screen_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_SCREEN_LOADED)
    {
        reset_page_defaults();
    }
}

void ui_event_Image9(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        _ui_screen_change(&ui_yuyueguahao1, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao1_screen_init);
    }
}

void ui_event_DepartmentDropdown(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED)
    {
        rebuild_doctor_dropdown(lv_dropdown_get_selected(ui_DepartmentDropdown));
        refresh_doctor_info();
    }
}

void ui_event_GenericSelection(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED)
    {
        refresh_doctor_info();
    }
}

void ui_event_ViewDoctorButton(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        update_selection_cache();
        
        // 确保弹出窗口已初始化
        if (ui_doctor_popup == NULL) {
            ui_doctor_popup_screen_init();
        }
        
        // 设置医生数据
        ui_doctor_popup_set_data(department_txt, doctor_txt);
        
        // 切换到弹出窗口
        _ui_screen_change(&ui_doctor_popup, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_doctor_popup_screen_init);
    }
}

void ui_event_Button3(lv_event_t *e)
{
    node_p existing;
    int remaining_slots;
    int selection_changed;

    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }

    update_selection_cache();
    import_appointments_from_file("../../data/appointments.txt");
    existing = find_appointment(patient_name_txt1, id_number_txt1);
    remaining_slots = appointment_catalog_get_remaining_slots(department_txt, doctor_txt, appointment_date_txt, appointment_time_txt);

    if (existing != NULL &&
        strcmp(existing->details.department, department_txt) == 0 &&
        strcmp(existing->details.doctor, doctor_txt) == 0 &&
        strcmp(existing->details.appointment_date, appointment_date_txt) == 0 &&
        strcmp(existing->details.appointment_time, appointment_time_txt) == 0)
    {
        ++remaining_slots;
    }

    if (remaining_slots <= 0)
    {
        set_form_hint("当前日期和时段号源已满请重新选择", lv_color_hex(0xD44F4F));
        return;
    }

    if (existing != NULL)
    {
        selection_changed = appointment_selection_changed(existing);
        modify_appointment(patient_name_txt1,
                           id_number_txt1,
                           department_txt,
                           doctor_txt,
                           appointment_date_txt,
                           appointment_time_txt,
                           registration_mode_txt,
                           selection_changed ? "-1" : NULL,
                           selection_changed ? "0" : NULL);
    }
    else
    {
        add_appointment(patient_name_txt1,
                        id_number_txt1,
                        department_txt,
                        doctor_txt,
                        appointment_date_txt,
                        appointment_time_txt,
                        registration_mode_txt);
    }

    export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
    export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);

    // 同步到服务器
    if (g_server_fd != -1) {
        packet_t reg_pkg;
        memset(&reg_pkg, 0, sizeof(reg_pkg));
        reg_pkg.opt = OPT_REGISTER;
        
        // 构造 JSON 字符串
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "name", patient_name_txt1);
        cJSON_AddStringToObject(root, "id_number", id_number_txt1);
        cJSON_AddStringToObject(root, "department", department_txt);
        cJSON_AddStringToObject(root, "doctor", doctor_txt);
        cJSON_AddStringToObject(root, "date", appointment_date_txt);
        cJSON_AddStringToObject(root, "time", appointment_time_txt);
        cJSON_AddStringToObject(root, "mode", registration_mode_txt);
        
        char *json_str = cJSON_PrintUnformatted(root);
        if (json_str) {
            reg_pkg.fsize = strlen(json_str);
            // 先发送包头
            if (send_pkg(g_server_fd, &reg_pkg) > 0) {
                // 再发送 JSON 负载
                write(g_server_fd, json_str, reg_pkg.fsize);
            }
            free(json_str);
        }
        cJSON_Delete(root);
        printf("[UI] 预约信息已同步至服务器\n");
    }

    existing = find_appointment(patient_name_txt1, id_number_txt1);
    ui_jiazai_configure("预约成功", "请前往自助查询查看预约结果", 0);
    if (ui_jiazai == NULL)
    {
        ui_jiazai_screen_init();
    }

    lv_bar_set_value(ui_Bar1, 0, LV_ANIM_OFF);
    _ui_bar_set_property(ui_Bar1, _UI_BAR_PROPERTY_VALUE_WITH_ANIM, 100);
    _ui_screen_change(&ui_jiazai, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_jiazai_screen_init);
    _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 1400, &ui_Home_screen_init);
}

void ui_yuyueguahao2_screen_init(void)
{
    ui_yuyueguahao2 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_yuyueguahao2, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_yuyueguahao2, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_yuyueguahao2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_yuyueguahao2, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_yuyueguahao2, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_yuyueguahao2, yuyueguahao2_screen_event_cb, LV_EVENT_SCREEN_LOADED, NULL);

    ui_Image9 = lv_img_create(ui_yuyueguahao2);
    lv_img_set_src(ui_Image9, &ui_img_back_png);
    lv_obj_set_width(ui_Image9, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image9, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Image9, -365);
    lv_obj_set_y(ui_Image9, -206);
    lv_obj_set_align(ui_Image9, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image9, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(ui_Image9, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);

    ui_Label14 = lv_label_create(ui_yuyueguahao2);
    lv_obj_set_width(ui_Label14, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label14, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label14, 0);
    lv_obj_set_y(ui_Label14, 15);
    lv_obj_set_align(ui_Label14, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label14, "预约挂号");
    lv_obj_set_style_text_color(ui_Label14, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label14, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label14, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Panel2 = lv_obj_create(ui_yuyueguahao2);
    lv_obj_set_width(ui_Panel2, 635);
    lv_obj_set_height(ui_Panel2, 368);
    lv_obj_set_align(ui_Panel2, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel2, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel2, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel2, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Panel2, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui_Panel2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui_Panel2, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Panel2, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Panel2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Panel2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Panel2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ModeLabel = lv_label_create(ui_Panel2);
    lv_obj_align(ui_ModeLabel, LV_ALIGN_TOP_LEFT, 50, 18);
    lv_label_set_text(ui_ModeLabel, "挂号方式");
    lv_obj_set_style_text_font(ui_ModeLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_ModeLabel, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ModeDropdown = lv_dropdown_create(ui_Panel2);
    lv_dropdown_set_options(ui_ModeDropdown, "按医生挂号\n按日期挂号\n今日挂号");
    lv_obj_set_width(ui_ModeDropdown, 200);
    lv_obj_align_to(ui_ModeDropdown, ui_ModeLabel, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_style_text_font(ui_ModeDropdown, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lv_dropdown_get_list(ui_ModeDropdown), &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *ui_LabelDept = lv_label_create(ui_Panel2);
    lv_obj_align(ui_LabelDept, LV_ALIGN_TOP_LEFT, 50, 92);
    lv_label_set_text(ui_LabelDept, "就诊科室");
    lv_obj_set_style_text_font(ui_LabelDept, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_LabelDept, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DepartmentDropdown = lv_dropdown_create(ui_Panel2);
    lv_dropdown_set_options(ui_DepartmentDropdown, "眼科\n口腔科\n骨科\n儿科\n皮肤科");
    lv_obj_set_width(ui_DepartmentDropdown, 200);
    lv_obj_align_to(ui_DepartmentDropdown, ui_LabelDept, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_style_text_font(ui_DepartmentDropdown, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lv_dropdown_get_list(ui_DepartmentDropdown), &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label13 = lv_label_create(ui_Panel2);
    lv_obj_align(ui_Label13, LV_ALIGN_TOP_LEFT, 50, 166);
    lv_label_set_text(ui_Label13, "主治医生");
    lv_obj_set_style_text_font(ui_Label13, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_Label13, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DoctorDropsown = lv_dropdown_create(ui_Panel2);
    lv_obj_set_width(ui_DoctorDropsown, 200);
    lv_obj_align_to(ui_DoctorDropsown, ui_Label13, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_style_text_font(ui_DoctorDropsown, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lv_dropdown_get_list(ui_DoctorDropsown), &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 查看医生详情按钮
    ui_ViewDoctorButton = lv_btn_create(ui_Panel2);
    lv_obj_set_width(ui_ViewDoctorButton, 80);
    lv_obj_set_height(ui_ViewDoctorButton, 35);
    lv_obj_align_to(ui_ViewDoctorButton, ui_DoctorDropsown, LV_ALIGN_OUT_RIGHT_MID, 15, 0);
    lv_obj_set_style_bg_color(ui_ViewDoctorButton, lv_color_hex(0x4CAF50), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ViewDoctorButton, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    lv_obj_t *btn_label = lv_label_create(ui_ViewDoctorButton);
    lv_obj_set_align(btn_label, LV_ALIGN_CENTER);
    lv_label_set_text(btn_label, "详情");
    lv_obj_set_style_text_font(btn_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateLabel = lv_label_create(ui_Panel2);
    lv_obj_align(ui_DateLabel, LV_ALIGN_TOP_LEFT, 380, 18);
    lv_label_set_text(ui_DateLabel, "预约日期");
    lv_obj_set_style_text_font(ui_DateLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_DateLabel, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateDropdown = lv_dropdown_create(ui_Panel2);
    lv_obj_set_width(ui_DateDropdown, 200);
    lv_obj_align_to(ui_DateDropdown, ui_DateLabel, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_style_text_font(ui_DateDropdown, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lv_dropdown_get_list(ui_DateDropdown), &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label15 = lv_label_create(ui_Panel2);
    lv_obj_align(ui_Label15, LV_ALIGN_TOP_LEFT, 380, 92);
    lv_label_set_text(ui_Label15, "就诊时段");
    lv_obj_set_style_text_font(ui_Label15, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_Label15, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_TimeDropsown = lv_dropdown_create(ui_Panel2);
    lv_dropdown_set_options(ui_TimeDropsown, "上午\n下午");
    lv_obj_set_width(ui_TimeDropsown, 200);
    lv_obj_align_to(ui_TimeDropsown, ui_Label15, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_style_text_font(ui_TimeDropsown, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lv_dropdown_get_list(ui_TimeDropsown), &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_RemainingLabel = lv_label_create(ui_Panel2);
    lv_obj_align(ui_RemainingLabel, LV_ALIGN_TOP_LEFT, 380, 166);
    lv_label_set_text(ui_RemainingLabel, "剩余号源量");
    lv_obj_set_style_text_font(ui_RemainingLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_RemainingLabel, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_RemainingValue = lv_label_create(ui_Panel2);
    lv_obj_align_to(ui_RemainingValue, ui_RemainingLabel, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_label_set_text(ui_RemainingValue, "--/--");
    lv_obj_set_style_text_font(ui_RemainingValue, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_FormHintLabel = lv_label_create(ui_Panel2);
    lv_obj_set_width(ui_FormHintLabel, 590);
    lv_obj_set_height(ui_FormHintLabel, LV_SIZE_CONTENT);
    lv_obj_align(ui_FormHintLabel, LV_ALIGN_BOTTOM_MID, 0, -74);
    lv_label_set_long_mode(ui_FormHintLabel, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui_FormHintLabel, "");
    lv_obj_set_style_text_align(ui_FormHintLabel, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_FormHintLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Button3 = lv_btn_create(ui_Panel2);
    lv_obj_set_width(ui_Button3, 110);
    lv_obj_set_height(ui_Button3, 50);
    lv_obj_set_align(ui_Button3, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Button3, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button3, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Button3, lv_color_hex(0x6CB6F3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label16 = lv_label_create(ui_Button3);
    lv_obj_set_width(ui_Label16, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label16, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label16, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label16, "确认提交");
    lv_obj_set_style_text_font(ui_Label16, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_add_event_cb(ui_Image9, ui_event_Image9, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_DepartmentDropdown, ui_event_DepartmentDropdown, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_DoctorDropsown, ui_event_GenericSelection, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_TimeDropsown, ui_event_GenericSelection, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_ModeDropdown, ui_event_GenericSelection, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_DateDropdown, ui_event_GenericSelection, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_Button3, ui_event_Button3, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ViewDoctorButton, ui_event_ViewDoctorButton, LV_EVENT_ALL, NULL);

    reset_page_defaults();
}

void ui_yuyueguahao2_screen_destroy(void)
{
    if (ui_yuyueguahao2)
        lv_obj_del(ui_yuyueguahao2);

    ui_yuyueguahao2 = NULL;
    ui_Image9 = NULL;
    ui_Label14 = NULL;
    ui_Panel2 = NULL;
    ui_Label13 = NULL;
    ui_Label15 = NULL;
    ui_TimeDropsown = NULL;
    ui_DoctorDropsown = NULL;
    ui_Button3 = NULL;
    ui_Label16 = NULL;
    ui_DepartmentDropdown = NULL;
    ui_ModeDropdown = NULL;
    ui_DateDropdown = NULL;
    ui_ViewDoctorButton = NULL;
    ui_ModeLabel = NULL;
    ui_DateLabel = NULL;
    ui_RemainingLabel = NULL;
    ui_RemainingValue = NULL;
    ui_FormHintLabel = NULL;
}

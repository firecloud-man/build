#include "../ui.h"

lv_obj_t *ui_yuyuequhao1 = NULL;
lv_obj_t *ui_Image12 = NULL;
lv_obj_t *ui_Label17 = NULL;
lv_obj_t *ui_Panel4 = NULL;
lv_obj_t *ui_xingming1 = NULL;
lv_obj_t *ui_labelisname2 = NULL;
lv_obj_t *ui_shenfenzheng1 = NULL;
lv_obj_t *ui_labelisid2 = NULL;
lv_obj_t *ui_Label19 = NULL;
lv_obj_t *ui_Button2 = NULL;
lv_obj_t *ui_Label20 = NULL;
lv_obj_t *ui_Keyboard2 = NULL;

static char patient_name_txt2[32];
static char id_number_txt2[19];

static void set_name_hint(const char *text)
{
    if (ui_labelisname2 != NULL)
    {
        lv_label_set_text(ui_labelisname2, text != NULL ? text : "");
    }
}

static void set_id_hint(const char *text)
{
    if (ui_labelisid2 != NULL)
    {
        lv_label_set_text(ui_labelisid2, text != NULL ? text : "");
    }
}

void ui_event_Image12(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_Home_screen_init);
        lv_textarea_set_text(ui_xingming1, "");
        lv_textarea_set_text(ui_shenfenzheng1, "");
        set_name_hint("");
        set_id_hint("");
    }
}

void ui_event_xingming1(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);
    if (code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_Keyboard2, ui_xingming1);
        _ui_flag_modify(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(patient_name_txt2, sizeof(patient_name_txt2), "%s", lv_textarea_get_text(target));
        if (strlen(patient_name_txt2) > 0)
        {
            set_name_hint("");
        }
    }
}

void ui_event_shenfenzheng1(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);
    if (code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_Keyboard2, ui_shenfenzheng1);
        _ui_flag_modify(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(id_number_txt2, sizeof(id_number_txt2), "%s", lv_textarea_get_text(target));
        if (strlen(id_number_txt2) >= 3 && isValidIDCard(id_number_txt2))
        {
            set_id_hint("");
        }
    }
}

void ui_event_Button2(lv_event_t *e)
{
    node_p find_node;
    char buf[8];

    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }

    if (strlen(patient_name_txt2) == 0)
    {
        set_name_hint("请输入姓名");
        return;
    }
    if (!isValidIDCard(id_number_txt2))
    {
        set_id_hint("身份证号无效");
        return;
    }

    import_appointments_from_file("../../data/appointments.txt");
    find_node = find_appointment(patient_name_txt2, id_number_txt2);
    if (find_node == NULL)
    {
        set_name_hint("未找到预约");
        set_id_hint("请先完成挂号");
        return;
    }

    lv_textarea_set_text(ui_xingming1, "");
    lv_textarea_set_text(ui_shenfenzheng1, "");
    set_name_hint("");
    set_id_hint("");

    if (strcmp(find_node->details.queue_number, "-1") == 0)
    {
        snprintf(buf, sizeof(buf), "%03d", ++que_num);
        modify_appointment(find_node->details.patient_name, find_node->details.id_number, NULL, NULL, NULL, NULL, NULL, buf, NULL);
        export_appointments_to_file("../../data/appointments.txt", EXPORT_MODE_OVERWRITE);
        export_appointments_to_file("../../data/gec_appointments.txt", EXPORT_MODE_OVERWRITE);
        find_node = find_appointment(patient_name_txt2, id_number_txt2);
        if (find_node == NULL) {
            // 处理错误：无法找到更新后的预约
            set_name_hint("取号失败");
            set_id_hint("请重试或联系工作人员");
            return;
        }
    }

    if (ui_yuyuequhao2 == NULL)
    {
        ui_yuyuequhao2_screen_init();
    }
    if (ui_jiazai == NULL)
    {
        ui_jiazai_screen_init();
    }

    if (ui_Label23 != NULL && find_node != NULL && find_node->details.queue_number != NULL) {
        lv_label_set_text(ui_Label23, find_node->details.queue_number);
    } else {
        // 错误处理
        set_name_hint("系统错误");
        set_id_hint("请联系技术人员");
        return;
    }
    ui_jiazai_configure("取号处理中", "正在同步号码信息请稍候", 0);
    lv_bar_set_value(ui_Bar1, 0, LV_ANIM_OFF);
    _ui_bar_set_property(ui_Bar1, _UI_BAR_PROPERTY_VALUE_WITH_ANIM, 100);
    _ui_screen_change(&ui_jiazai, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_jiazai_screen_init);
    _ui_screen_change(&ui_yuyuequhao2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 1200, &ui_yuyuequhao2_screen_init);
}

void ui_event_Keyboard2(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CANCEL || code == LV_EVENT_READY)
    {
        _ui_flag_modify(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
}

void ui_yuyuequhao1_screen_init(void)
{
    ui_yuyuequhao1 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_yuyuequhao1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_yuyuequhao1, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_yuyuequhao1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_yuyuequhao1, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_yuyuequhao1, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image12 = lv_img_create(ui_yuyuequhao1);
    lv_img_set_src(ui_Image12, &ui_img_back_png);
    lv_obj_set_width(ui_Image12, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image12, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Image12, -365);
    lv_obj_set_y(ui_Image12, -206);
    lv_obj_set_align(ui_Image12, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image12, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(ui_Image12, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);

    ui_Label17 = lv_label_create(ui_yuyuequhao1);
    lv_obj_set_width(ui_Label17, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label17, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label17, 0);
    lv_obj_set_y(ui_Label17, 15);
    lv_obj_set_align(ui_Label17, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label17, "预约取号");
    lv_obj_set_style_text_color(ui_Label17, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label17, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label17, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Panel4 = lv_obj_create(ui_yuyuequhao1);
    lv_obj_set_width(ui_Panel4, 635);
    lv_obj_set_height(ui_Panel4, 368);
    lv_obj_set_align(ui_Panel4, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel4, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel4, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel4, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Panel4, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui_Panel4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui_Panel4, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Panel4, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Panel4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Panel4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Panel4, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_xingming1 = lv_textarea_create(ui_Panel4);
    lv_obj_set_width(ui_xingming1, 370);
    lv_obj_set_height(ui_xingming1, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_xingming1, -1);
    lv_obj_set_y(ui_xingming1, -50);
    lv_obj_set_align(ui_xingming1, LV_ALIGN_CENTER);
    lv_textarea_set_max_length(ui_xingming1, 24);
    lv_textarea_set_placeholder_text(ui_xingming1, "请输入姓名");
    lv_textarea_set_one_line(ui_xingming1, true);
    lv_obj_set_style_text_font(ui_xingming1, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_xingming1, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_xingming1, lv_color_hex(0x9791FF), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ui_xingming1, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(ui_xingming1, 3, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_labelisname2 = lv_label_create(ui_Panel4);
    lv_obj_set_width(ui_labelisname2, 160);
    lv_obj_align_to(ui_labelisname2, ui_xingming1, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_label_set_text(ui_labelisname2, "");
    lv_obj_set_style_text_font(ui_labelisname2, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_labelisname2, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_shenfenzheng1 = lv_textarea_create(ui_Panel4);
    lv_obj_set_width(ui_shenfenzheng1, 370);
    lv_obj_set_height(ui_shenfenzheng1, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_shenfenzheng1, 1);
    lv_obj_set_y(ui_shenfenzheng1, 40);
    lv_obj_set_align(ui_shenfenzheng1, LV_ALIGN_CENTER);
    lv_textarea_set_max_length(ui_shenfenzheng1, 18);
    lv_textarea_set_placeholder_text(ui_shenfenzheng1, "身份证号");
    lv_textarea_set_one_line(ui_shenfenzheng1, true);
    lv_textarea_set_accepted_chars(ui_shenfenzheng1, "0123456789Xx");
    lv_obj_set_style_text_font(ui_shenfenzheng1, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_shenfenzheng1, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_shenfenzheng1, lv_color_hex(0x9791FF), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ui_shenfenzheng1, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(ui_shenfenzheng1, 3, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_labelisid2 = lv_label_create(ui_Panel4);
    lv_obj_set_width(ui_labelisid2, 180);
    lv_obj_align_to(ui_labelisid2, ui_shenfenzheng1, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_label_set_text(ui_labelisid2, "");
    lv_obj_set_style_text_font(ui_labelisid2, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_labelisid2, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label19 = lv_label_create(ui_Panel4);
    lv_obj_set_width(ui_Label19, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label19, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label19, 0);
    lv_obj_set_y(ui_Label19, 11);
    lv_obj_set_align(ui_Label19, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label19, "请输入挂号时登记的姓名和身份证");
    lv_obj_set_style_text_color(ui_Label19, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label19, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label19, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Button2 = lv_btn_create(ui_Panel4);
    lv_obj_set_width(ui_Button2, 100);
    lv_obj_set_height(ui_Button2, 50);
    lv_obj_set_x(ui_Button2, 0);
    lv_obj_set_y(ui_Button2, -10);
    lv_obj_set_align(ui_Button2, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Button2, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button2, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Button2, lv_color_hex(0x6CB6F3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label20 = lv_label_create(ui_Button2);
    lv_obj_set_width(ui_Label20, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label20, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label20, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label20, "确认提交");
    lv_obj_set_style_text_font(ui_Label20, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Keyboard2 = lv_100ask_pinyin_ime_create(ui_yuyuequhao1);
    lv_obj_set_width(ui_Keyboard2, 635);
    lv_obj_set_height(ui_Keyboard2, 200);
    lv_obj_set_align(ui_Keyboard2, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_Keyboard2, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    lv_obj_add_event_cb(ui_Image12, ui_event_Image12, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_xingming1, ui_event_xingming1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_shenfenzheng1, ui_event_shenfenzheng1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Button2, ui_event_Button2, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Keyboard2, ui_event_Keyboard2, LV_EVENT_ALL, NULL);
}

void ui_yuyuequhao1_screen_destroy(void)
{
    if (ui_yuyuequhao1)
        lv_obj_del(ui_yuyuequhao1);

    ui_yuyuequhao1 = NULL;
    ui_Image12 = NULL;
    ui_Label17 = NULL;
    ui_Panel4 = NULL;
    ui_xingming1 = NULL;
    ui_labelisname2 = NULL;
    ui_shenfenzheng1 = NULL;
    ui_labelisid2 = NULL;
    ui_Label19 = NULL;
    ui_Button2 = NULL;
    ui_Label20 = NULL;
    ui_Keyboard2 = NULL;
}

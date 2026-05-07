#include "../ui.h"
#include "../my_network/client/client.h"

lv_obj_t *ui_yuyueguahao1 = NULL;
lv_obj_t *ui_Image1 = NULL;
lv_obj_t *ui_Label1 = NULL;
lv_obj_t *ui_Panel1 = NULL;
lv_obj_t *ui_xingming = NULL;
lv_obj_t *ui_shenfenzheng = NULL;
lv_obj_t *ui_Label9 = NULL;
lv_obj_t *ui_Button1 = NULL;
lv_obj_t *ui_Label11 = NULL;
lv_obj_t *ui_Keyboard1 = NULL;
lv_obj_t *ui_labelisid = NULL;

static bool isid_flag = false;
static bool isname_flag = false;
static char patient_name_txt[32];
static char id_number_txt[19];
char patient_name_txt1[32];
char id_number_txt1[19];

static void set_form_hint(const char *text, lv_color_t color)
{
    if (ui_labelisid == NULL)
    {
        return;
    }

    lv_label_set_text(ui_labelisid, text != NULL ? text : "");
    lv_obj_set_style_text_color(ui_labelisid, color, LV_PART_MAIN | LV_STATE_DEFAULT);
}

void ui_event_Image1(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_yuyueguahao2_set_force_today_mode(0);
        _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_Home_screen_init);
        set_form_hint("", lv_color_hex(0xFF0000));
        lv_textarea_set_text(ui_xingming, "");
        lv_textarea_set_text(ui_shenfenzheng, "");
    }
}

void ui_event_xingming(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    if (event_code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_Keyboard1, ui_xingming);
        _ui_flag_modify(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (event_code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (event_code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(patient_name_txt, sizeof(patient_name_txt), "%s", lv_textarea_get_text(target));
        isname_flag = strlen(patient_name_txt) > 0;
        if (isname_flag)
        {
            set_form_hint("", lv_color_hex(0xFF0000));
        }
    }
}

void ui_event_shenfenzheng(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    if (event_code == LV_EVENT_FOCUSED)
    {
        _ui_keyboard_set_target(ui_Keyboard1, ui_shenfenzheng);
        _ui_flag_modify(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    else if (event_code == LV_EVENT_DEFOCUSED)
    {
        _ui_flag_modify(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
    else if (event_code == LV_EVENT_VALUE_CHANGED)
    {
        snprintf(id_number_txt, sizeof(id_number_txt), "%s", lv_textarea_get_text(target));
        isid_flag = isValidIDCard(id_number_txt);
        if (strlen(id_number_txt) >= 3)
        {
            if (isid_flag)
            {
                set_form_hint("格式正确", lv_color_hex(0x1E9E61));
            }
            else
            {
                set_form_hint("请输入数字", lv_color_hex(0xFF0000));
            }
        }
        else
        {
            set_form_hint("请输入至少3位数字", lv_color_hex(0xFF0000));
        }
    }
}

void ui_event_Button1(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        if (!isname_flag)
        {
            set_form_hint("请输入挂号人姓名", lv_color_hex(0xFF0000));
            return;
        }
        if (!isid_flag)
        {
            set_form_hint("请输入有效身份证号", lv_color_hex(0xFF0000));
            return;
        }

        snprintf(patient_name_txt1, sizeof(patient_name_txt1), "%s", patient_name_txt);
        snprintf(id_number_txt1, sizeof(id_number_txt1), "%s", id_number_txt);

        // 向服务器报告登录行为
        if (g_server_fd != -1) {
            packet_t login_pkg;
            memset(&login_pkg, 0, sizeof(login_pkg));
            login_pkg.opt = OPT_LOGIN;
            snprintf(login_pkg.fname, sizeof(login_pkg.fname), "%s|%s", patient_name_txt1, id_number_txt1);
            send_pkg(g_server_fd, &login_pkg);
        }

        set_form_hint("", lv_color_hex(0xFF0000));
        lv_textarea_set_text(ui_xingming, "");
        lv_textarea_set_text(ui_shenfenzheng, "");
        isid_flag = false;
        isname_flag = false;
        _ui_screen_change(&ui_yuyueguahao2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao2_screen_init);
    }
}

void ui_event_Keyboard1(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if (event_code == LV_EVENT_CANCEL || event_code == LV_EVENT_READY)
    {
        _ui_flag_modify(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
}

void ui_yuyueguahao1_screen_init(void)
{
    ui_yuyueguahao1 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_yuyueguahao1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_yuyueguahao1, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_yuyueguahao1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_yuyueguahao1, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_yuyueguahao1, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image1 = lv_img_create(ui_yuyueguahao1);
    lv_img_set_src(ui_Image1, &ui_img_back_png);
    lv_obj_set_width(ui_Image1, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image1, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Image1, -365);
    lv_obj_set_y(ui_Image1, -206);
    lv_obj_set_align(ui_Image1, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image1, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);

    ui_Label1 = lv_label_create(ui_yuyueguahao1);
    lv_obj_set_width(ui_Label1, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label1, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label1, 0);
    lv_obj_set_y(ui_Label1, 15);
    lv_obj_set_align(ui_Label1, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label1, "预约挂号");
    lv_obj_set_style_text_color(ui_Label1, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label1, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Panel1 = lv_obj_create(ui_yuyueguahao1);
    lv_obj_set_width(ui_Panel1, 635);
    lv_obj_set_height(ui_Panel1, 368);
    lv_obj_set_align(ui_Panel1, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel1, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel1, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Panel1, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui_Panel1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui_Panel1, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Panel1, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Panel1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Panel1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Panel1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_xingming = lv_textarea_create(ui_Panel1);
    lv_obj_set_width(ui_xingming, 370);
    lv_obj_set_height(ui_xingming, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_xingming, -1);
    lv_obj_set_y(ui_xingming, -55);
    lv_obj_set_align(ui_xingming, LV_ALIGN_CENTER);
    lv_textarea_set_max_length(ui_xingming, 24);
    lv_textarea_set_placeholder_text(ui_xingming, "请输入姓名");
    lv_textarea_set_one_line(ui_xingming, true);
    lv_obj_set_style_text_font(ui_xingming, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_xingming, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_xingming, lv_color_hex(0x9791FF), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ui_xingming, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(ui_xingming, 3, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_shenfenzheng = lv_textarea_create(ui_Panel1);
    lv_obj_set_width(ui_shenfenzheng, 370);
    lv_obj_set_height(ui_shenfenzheng, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_shenfenzheng, 1);
    lv_obj_set_y(ui_shenfenzheng, 28);
    lv_obj_set_align(ui_shenfenzheng, LV_ALIGN_CENTER);
    lv_textarea_set_max_length(ui_shenfenzheng, 18);
    lv_textarea_set_placeholder_text(ui_shenfenzheng, "身份证号");
    lv_textarea_set_one_line(ui_shenfenzheng, true);
    lv_textarea_set_accepted_chars(ui_shenfenzheng, "0123456789Xx");
    lv_obj_set_style_text_font(ui_shenfenzheng, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_shenfenzheng, &HYZH, LV_PART_TEXTAREA_PLACEHOLDER | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_shenfenzheng, lv_color_hex(0x9791FF), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ui_shenfenzheng, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(ui_shenfenzheng, 3, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_labelisid = lv_label_create(ui_Panel1);
    lv_obj_set_width(ui_labelisid, 420);
    lv_obj_set_height(ui_labelisid, LV_SIZE_CONTENT);
    lv_obj_align_to(ui_labelisid, ui_shenfenzheng, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_label_set_long_mode(ui_labelisid, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui_labelisid, "");
    lv_obj_set_style_text_align(ui_labelisid, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_labelisid, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_labelisid, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label9 = lv_label_create(ui_Panel1);
    lv_obj_set_width(ui_Label9, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label9, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label9, 0);
    lv_obj_set_y(ui_Label9, 11);
    lv_obj_set_align(ui_Label9, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label9, "请填写您的个人信息");
    lv_obj_set_style_text_color(ui_Label9, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label9, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Button1 = lv_btn_create(ui_Panel1);
    lv_obj_set_width(ui_Button1, 100);
    lv_obj_set_height(ui_Button1, 50);
    lv_obj_set_x(ui_Button1, 0);
    lv_obj_set_y(ui_Button1, -10);
    lv_obj_set_align(ui_Button1, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Button1, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button1, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Button1, lv_color_hex(0x6CB6F3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label11 = lv_label_create(ui_Button1);
    lv_obj_set_width(ui_Label11, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label11, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label11, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label11, "确认提交");
    lv_obj_set_style_text_font(ui_Label11, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Keyboard1 = lv_100ask_pinyin_ime_create(ui_yuyueguahao1);
    lv_obj_set_width(ui_Keyboard1, 635);
    lv_obj_set_height(ui_Keyboard1, 200);
    lv_obj_set_align(ui_Keyboard1, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_Keyboard1, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    lv_obj_add_event_cb(ui_Image1, ui_event_Image1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_xingming, ui_event_xingming, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_shenfenzheng, ui_event_shenfenzheng, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Button1, ui_event_Button1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Keyboard1, ui_event_Keyboard1, LV_EVENT_ALL, NULL);
}

void ui_yuyueguahao1_screen_destroy(void)
{
    if (ui_yuyueguahao1)
        lv_obj_del(ui_yuyueguahao1);

    ui_yuyueguahao1 = NULL;
    ui_Image1 = NULL;
    ui_Label1 = NULL;
    ui_Panel1 = NULL;
    ui_xingming = NULL;
    ui_shenfenzheng = NULL;
    ui_labelisid = NULL;
    ui_Label9 = NULL;
    ui_Button1 = NULL;
    ui_Label11 = NULL;
    ui_Keyboard1 = NULL;
}

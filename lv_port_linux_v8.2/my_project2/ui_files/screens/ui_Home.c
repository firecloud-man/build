#include "../ui.h"

lv_obj_t *ui_Home = NULL;
lv_obj_t *ui_HospitalIcon = NULL;
lv_obj_t *ui_HospitalName = NULL;
lv_obj_t *ui_ProjectsButton = NULL;
lv_obj_t *ui_ProjectBtn1 = NULL;
lv_obj_t *ui_Image10 = NULL;
lv_obj_t *ui_Label10 = NULL;
lv_obj_t *ui_ProjectBtn2 = NULL;
lv_obj_t *ui_Image2 = NULL;
lv_obj_t *ui_Label2 = NULL;
lv_obj_t *ui_ProjectBtn3 = NULL;
lv_obj_t *ui_Image3 = NULL;
lv_obj_t *ui_Label3 = NULL;
lv_obj_t *ui_ProjectBtn4 = NULL;
lv_obj_t *ui_Image4 = NULL;
lv_obj_t *ui_Label4 = NULL;
lv_obj_t *ui_ProjectBtn5 = NULL;
lv_obj_t *ui_Image5 = NULL;
lv_obj_t *ui_Label5 = NULL;
lv_obj_t *ui_ProjectBtn6 = NULL;
lv_obj_t *ui_Image6 = NULL;
lv_obj_t *ui_Label6 = NULL;
lv_obj_t *ui_ProjectBtn7 = NULL;
lv_obj_t *ui_Image7 = NULL;
lv_obj_t *ui_Label7 = NULL;
lv_obj_t *ui_ProjectBtn8 = NULL;
lv_obj_t *ui_Image8 = NULL;
lv_obj_t *ui_Label8 = NULL;
lv_obj_t *ui_HomeStatusPanel = NULL;
lv_obj_t *ui_HomeTimeLabel = NULL;
lv_obj_t *ui_HomeWeatherLabel = NULL;
lv_obj_t *ui_ExitButton = NULL;

static lv_timer_t *home_status_timer = NULL;

static void home_status_refresh_cb(lv_timer_t *timer)
{
    home_status_snapshot_t snapshot;
    (void)timer;

    if (ui_HospitalName == NULL || ui_HomeTimeLabel == NULL || ui_HomeWeatherLabel == NULL)
    {
        return;
    }

    time_weather_server_get_snapshot(&snapshot);
    lv_label_set_text(ui_HospitalName, snapshot.title_text);
    lv_label_set_text(ui_HomeTimeLabel, snapshot.time_text);
    lv_label_set_text(ui_HomeWeatherLabel, snapshot.weather_text);
}

static void show_home_loading_feedback(const char *status_text, const char *tips_text)
{
    ui_jiazai_configure(status_text, tips_text, 0);
    if (ui_jiazai == NULL)
    {
        ui_jiazai_screen_init();
    }

    if (ui_Bar1 != NULL)
    {
        lv_bar_set_value(ui_Bar1, 0, LV_ANIM_OFF);
        _ui_bar_set_property(ui_Bar1, _UI_BAR_PROPERTY_VALUE_WITH_ANIM, 100);
    }

    _ui_screen_change(&ui_jiazai, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_jiazai_screen_init);
    _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 1400, &ui_Home_screen_init);
}

// event funtions

void ui_event_ProjectBtn1(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        _ui_screen_change(&ui_yuyueguahao1, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao1_screen_init);
    }
}

void ui_event_ProjectBtn2(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        _ui_screen_change(&ui_yuyuequhao1, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyuequhao1_screen_init);
    }
}

void ui_event_ProjectBtn3(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        ui_yuyueguahao2_set_force_today_mode(1);
        _ui_screen_change(&ui_yuyueguahao1, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao1_screen_init);
    }
}

void ui_event_ProjectBtn4(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        show_home_loading_feedback("缴费功能筹备中", "自助缴费模块已预留，当前演示版本请前往人工窗口完成缴费。");
    }
}

void ui_event_ProjectBtn5(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        show_home_loading_feedback("建卡功能筹备中", "自助建卡模块已预留，当前演示版本请前往人工窗口办理建卡。");
    }
}

void ui_event_ProjectBtn6(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        lv_bar_set_value(ui_Bar1, 0, LV_ANIM_OFF);
        _ui_bar_set_property(ui_Bar1, _UI_BAR_PROPERTY_VALUE_WITH_ANIM, 100);
        _ui_flag_modify(ui_Label25, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
        _ui_flag_modify(ui_Label18, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
        _ui_screen_change(&ui_jiazai, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_jiazai_screen_init);
        _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 1200, &ui_Home_screen_init);
    }
}

void ui_event_ProjectBtn7(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        import_appointments_from_file("../../data/appointments.txt");
        _ui_screen_change(&ui_zizhuchaxun, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_zizhuchaxun_screen_init);
    }
}

void ui_event_ProjectBtn8(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_RELEASED)
    {
        show_home_loading_feedback("退卡功能筹备中", "退卡功能已预留，当前演示版本请前往人工窗口办理退卡。");
    }
}

void ui_event_ExitButton(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_LONG_PRESSED)
    {
        // 切换到退出屏幕
        _ui_screen_change(&ui_exit, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_exit_screen_init);
    }
}

void ui_event_HomeStatusPanel(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    if (event_code == LV_EVENT_PRESSED)
    {
        lv_obj_set_style_transform_zoom(target, 280, 0); // 略微放大 (默认 256)
    }
    else if (event_code == LV_EVENT_RELEASED || event_code == LV_EVENT_PRESS_LOST)
    {
        lv_obj_set_style_transform_zoom(target, 256, 0); // 恢复原始大小
    }
    else if (event_code == LV_EVENT_LONG_PRESSED)
    {
        time_weather_server_refresh_weather();
        // 放大效果在长按期间保持，直至松开
    }
}

// build funtions

void ui_Home_screen_init(void)
{

    ui_Home = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Home, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_flex_flow(ui_Home, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(ui_Home, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(ui_Home, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Home, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Home, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Home, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_Home, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_HospitalIcon = lv_obj_create(ui_Home);
    lv_obj_remove_style_all(ui_HospitalIcon);
    lv_obj_set_width(ui_HospitalIcon, 360);
    lv_obj_set_height(ui_HospitalIcon, 30);
    lv_obj_set_x(ui_HospitalIcon, 0);
    lv_obj_set_y(ui_HospitalIcon, 25);
    lv_obj_set_align(ui_HospitalIcon, LV_ALIGN_TOP_MID);
    lv_obj_set_flex_flow(ui_HospitalIcon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_HospitalIcon, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(ui_HospitalIcon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_HospitalName = lv_label_create(ui_HospitalIcon);
    lv_obj_set_width(ui_HospitalName, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_HospitalName, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_HospitalName, -233);
    lv_obj_set_y(ui_HospitalName, -165);
    lv_obj_set_align(ui_HospitalName, LV_ALIGN_CENTER);
    lv_label_set_text(ui_HospitalName, "ETS医疗挂号系统");
    lv_obj_set_style_text_align(ui_HospitalName, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_HospitalName, lv_color_hex(0xFF48A9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_HospitalName, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_HospitalName, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建退出按钮（左上角）
    ui_ExitButton = lv_btn_create(ui_Home);
    lv_obj_set_width(ui_ExitButton, 60);
    lv_obj_set_height(ui_ExitButton, 40);
    lv_obj_set_x(ui_ExitButton, 20);
    lv_obj_set_y(ui_ExitButton, 15);
    lv_obj_set_align(ui_ExitButton, LV_ALIGN_TOP_LEFT);
    lv_obj_set_style_radius(ui_ExitButton, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_ExitButton, lv_color_hex(0xFF5555), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ExitButton, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ExitButton, lv_color_hex(0xFF5555), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ExitButton, 120, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_ExitButton, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    lv_obj_t *exit_label = lv_label_create(ui_ExitButton);
    lv_label_set_text(exit_label, "退出");
    lv_obj_set_style_text_color(exit_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(exit_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(exit_label);
    
    lv_obj_add_event_cb(ui_ExitButton, ui_event_ExitButton, LV_EVENT_ALL, NULL);

    ui_HomeStatusPanel = lv_obj_create(ui_Home);
    lv_obj_set_width(ui_HomeStatusPanel, 290);
    lv_obj_set_height(ui_HomeStatusPanel, 56);
    lv_obj_set_x(ui_HomeStatusPanel, -20);
    lv_obj_set_y(ui_HomeStatusPanel, 15);
    lv_obj_set_align(ui_HomeStatusPanel, LV_ALIGN_TOP_RIGHT);
    lv_obj_add_flag(ui_HomeStatusPanel, LV_OBJ_FLAG_CLICKABLE); /// 使其可点击以响应长按
    lv_obj_clear_flag(ui_HomeStatusPanel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(ui_HomeStatusPanel, ui_event_HomeStatusPanel, LV_EVENT_ALL, NULL);
    lv_obj_set_style_radius(ui_HomeStatusPanel, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_HomeStatusPanel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_HomeStatusPanel, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_HomeStatusPanel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_HomeStatusPanel, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_HomeStatusPanel, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_HomeStatusPanel, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_HomeStatusPanel, 6, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_HomeTimeLabel = lv_label_create(ui_HomeStatusPanel);
    lv_obj_set_width(ui_HomeTimeLabel, 260);
    lv_obj_set_height(ui_HomeTimeLabel, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_HomeTimeLabel, LV_ALIGN_TOP_RIGHT);
    lv_label_set_long_mode(ui_HomeTimeLabel, LV_LABEL_LONG_CLIP);
    lv_label_set_text(ui_HomeTimeLabel, "北京时间: syncing...");
    lv_obj_set_style_text_align(ui_HomeTimeLabel, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_HomeTimeLabel, lv_color_hex(0x24478F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_HomeTimeLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_HomeWeatherLabel = lv_label_create(ui_HomeStatusPanel);
    lv_obj_set_width(ui_HomeWeatherLabel, 260);
    lv_obj_set_height(ui_HomeWeatherLabel, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_HomeWeatherLabel, LV_ALIGN_BOTTOM_RIGHT);
    lv_label_set_long_mode(ui_HomeWeatherLabel, LV_LABEL_LONG_CLIP);
    lv_label_set_text(ui_HomeWeatherLabel, "天气: syncing...");
    lv_obj_set_style_text_align(ui_HomeWeatherLabel, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_HomeWeatherLabel, lv_color_hex(0x2E6F40), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_HomeWeatherLabel, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ProjectsButton = lv_obj_create(ui_Home);
    lv_obj_remove_style_all(ui_ProjectsButton);
    lv_obj_set_width(ui_ProjectsButton, 720);
    lv_obj_set_height(ui_ProjectsButton, 320);
    lv_obj_set_y(ui_ProjectsButton, 30);
    lv_obj_set_align(ui_ProjectsButton, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_ProjectsButton, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_ProjectBtn1 = lv_btn_create(ui_ProjectsButton);
    lv_obj_set_width(ui_ProjectBtn1, 310);
    lv_obj_set_height(ui_ProjectBtn1, 130);
    lv_obj_align(ui_ProjectBtn1, LV_ALIGN_CENTER, -165, -80);
    lv_obj_set_flex_flow(ui_ProjectBtn1, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_ProjectBtn1, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(ui_ProjectBtn1, LV_OBJ_FLAG_SCROLL_ON_FOCUS);                       /// Flags
    lv_obj_clear_flag(ui_ProjectBtn1, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_radius(ui_ProjectBtn1, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_ProjectBtn1, lv_color_hex(0x7C83FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ProjectBtn1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ProjectBtn1, lv_color_hex(0x7C83FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ProjectBtn1, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_ProjectBtn1, 26, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_ProjectBtn1, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ProjectBtn1, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_ProjectBtn1, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image10 = lv_img_create(ui_ProjectBtn1);
    lv_img_set_src(ui_Image10, &ui_img_yuyueguahao_png);
    lv_obj_add_flag(ui_Image10, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image10, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_img_set_zoom(ui_Image10, 220);

    ui_Label10 = lv_label_create(ui_ProjectBtn1);
    lv_label_set_text(ui_Label10, "预约挂号");
    lv_obj_set_style_text_color(ui_Label10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label10, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ProjectBtn2 = lv_btn_create(ui_ProjectsButton);
    lv_obj_set_width(ui_ProjectBtn2, 310);
    lv_obj_set_height(ui_ProjectBtn2, 130);
    lv_obj_align(ui_ProjectBtn2, LV_ALIGN_CENTER, 165, -80);
    lv_obj_set_flex_flow(ui_ProjectBtn2, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_ProjectBtn2, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(ui_ProjectBtn2, LV_OBJ_FLAG_SCROLL_ON_FOCUS);                       /// Flags
    lv_obj_clear_flag(ui_ProjectBtn2, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_radius(ui_ProjectBtn2, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_ProjectBtn2, lv_color_hex(0xFC619A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ProjectBtn2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ProjectBtn2, lv_color_hex(0xFC619A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ProjectBtn2, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_ProjectBtn2, 26, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_ProjectBtn2, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ProjectBtn2, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_ProjectBtn2, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image2 = lv_img_create(ui_ProjectBtn2);
    lv_img_set_src(ui_Image2, &ui_img_yuyuequhao_png);
    lv_obj_add_flag(ui_Image2, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image2, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_img_set_zoom(ui_Image2, 220);

    ui_Label2 = lv_label_create(ui_ProjectBtn2);
    lv_label_set_text(ui_Label2, "预约取号");
    lv_obj_set_style_text_color(ui_Label2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label2, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ProjectBtn7 = lv_btn_create(ui_ProjectsButton);
    lv_obj_set_width(ui_ProjectBtn7, 310);
    lv_obj_set_height(ui_ProjectBtn7, 130);
    lv_obj_align(ui_ProjectBtn7, LV_ALIGN_CENTER, -165, 80);
    lv_obj_set_flex_flow(ui_ProjectBtn7, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_ProjectBtn7, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(ui_ProjectBtn7, LV_OBJ_FLAG_SCROLL_ON_FOCUS);                       /// Flags
    lv_obj_clear_flag(ui_ProjectBtn7, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_radius(ui_ProjectBtn7, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_ProjectBtn7, lv_color_hex(0xEDA424), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ProjectBtn7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ProjectBtn7, lv_color_hex(0xEDA424), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ProjectBtn7, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_ProjectBtn7, 26, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_ProjectBtn7, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ProjectBtn7, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_ProjectBtn7, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image7 = lv_img_create(ui_ProjectBtn7);
    lv_img_set_src(ui_Image7, &ui_img_zizhuchaxun_png);
    lv_obj_add_flag(ui_Image7, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image7, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_img_set_zoom(ui_Image7, 220);

    ui_Label7 = lv_label_create(ui_ProjectBtn7);
    lv_label_set_text(ui_Label7, "自助查询");
    lv_obj_set_style_text_color(ui_Label7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label7, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ProjectBtn6 = lv_btn_create(ui_ProjectsButton);
    lv_obj_set_width(ui_ProjectBtn6, 310);
    lv_obj_set_height(ui_ProjectBtn6, 130);
    lv_obj_align(ui_ProjectBtn6, LV_ALIGN_CENTER, 165, 80);
    lv_obj_set_flex_flow(ui_ProjectBtn6, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_ProjectBtn6, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(ui_ProjectBtn6, LV_OBJ_FLAG_SCROLL_ON_FOCUS);                       /// Flags
    lv_obj_clear_flag(ui_ProjectBtn6, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_radius(ui_ProjectBtn6, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_ProjectBtn6, lv_color_hex(0x2AB773), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ProjectBtn6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ProjectBtn6, lv_color_hex(0x2AB773), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ProjectBtn6, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_ProjectBtn6, 26, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_ProjectBtn6, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ProjectBtn6, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_ProjectBtn6, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image6 = lv_img_create(ui_ProjectBtn6);
    lv_img_set_src(ui_Image6, &ui_img_baogaodayin_png);
    lv_obj_add_flag(ui_Image6, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image6, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_img_set_zoom(ui_Image6, 220);

    ui_Label6 = lv_label_create(ui_ProjectBtn6);
    lv_label_set_text(ui_Label6, "报告打印");
    lv_obj_set_style_text_color(ui_Label6, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label6, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_add_event_cb(ui_ProjectBtn1, ui_event_ProjectBtn1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ProjectBtn2, ui_event_ProjectBtn2, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ProjectBtn6, ui_event_ProjectBtn6, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ProjectBtn7, ui_event_ProjectBtn7, LV_EVENT_ALL, NULL);

    time_weather_server_init();
    home_status_refresh_cb(NULL);
    if (home_status_timer == NULL)
    {
        home_status_timer = lv_timer_create(home_status_refresh_cb, 1000, NULL);
    }

    // lv_timer_t *import_timer = lv_timer_create(timer_import_cb, 5000, NULL);
}

void ui_Home_screen_destroy(void)
{
    if (home_status_timer != NULL)
    {
        lv_timer_del(home_status_timer);
        home_status_timer = NULL;
    }

    if (ui_Home)
        lv_obj_del(ui_Home);

    // NULL screen variables
    ui_Home = NULL;
    ui_HospitalIcon = NULL;
    ui_HospitalName = NULL;
    ui_ProjectsButton = NULL;
    ui_ProjectBtn1 = NULL;
    ui_Image10 = NULL;
    ui_Label10 = NULL;
    ui_ProjectBtn2 = NULL;
    ui_Image2 = NULL;
    ui_Label2 = NULL;
    ui_ProjectBtn3 = NULL;
    ui_Image3 = NULL;
    ui_Label3 = NULL;
    ui_ProjectBtn4 = NULL;
    ui_Image4 = NULL;
    ui_Label4 = NULL;
    ui_ProjectBtn5 = NULL;
    ui_Image5 = NULL;
    ui_Label5 = NULL;
    ui_ProjectBtn6 = NULL;
    ui_Image6 = NULL;
    ui_Label6 = NULL;
    ui_ProjectBtn7 = NULL;
    ui_Image7 = NULL;
    ui_Label7 = NULL;
    ui_ProjectBtn8 = NULL;
    ui_Image8 = NULL;
    ui_Label8 = NULL;
    ui_HomeStatusPanel = NULL;
    ui_HomeTimeLabel = NULL;
    ui_HomeWeatherLabel = NULL;
    ui_ExitButton = NULL;
}

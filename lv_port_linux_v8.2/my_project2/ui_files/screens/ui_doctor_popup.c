#include "../ui.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

lv_obj_t *ui_doctor_popup = NULL;
lv_obj_t *ui_doctor_name_label = NULL;
lv_obj_t *ui_doctor_title_label = NULL;
lv_obj_t *ui_doctor_intro_label = NULL;
lv_obj_t *ui_calendar = NULL;
lv_obj_t *ui_chief_doctors_label = NULL;
lv_obj_t *ui_close_button = NULL;

// 当前显示的医生信息
static char g_current_department[64] = {0};
static char g_current_doctor[64] = {0};

static void calendar_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_current_target(e);

    if(code == LV_EVENT_VALUE_CHANGED) {
        lv_calendar_date_t date;
        if(lv_calendar_get_pressed_date(obj, &date)) {
            printf("[Calendar] Clicked date: %d-%02d-%02d\n", date.year, date.month, date.day);
            
            // 尝试在可选日期列表中匹配
            char clicked_date_str[16];
            snprintf(clicked_date_str, sizeof(clicked_date_str), "%d-%02d-%02d", date.year, date.month, date.day);
            
            int found_index = -1;
            for(int i = 0; i < APPOINTMENT_DATE_OPTION_COUNT; i++) {
                char opt_date[16];
                appointment_catalog_get_date_text(i, opt_date, sizeof(opt_date));
                if(strcmp(clicked_date_str, opt_date) == 0) {
                    found_index = i;
                    break;
                }
            }
            
            if(found_index != -1) {
                // 检查是否有号 (至少一个时段有号)
                int morning = appointment_catalog_get_remaining_slots(g_current_department, g_current_doctor, clicked_date_str, "上午");
                int afternoon = appointment_catalog_get_remaining_slots(g_current_department, g_current_doctor, clicked_date_str, "下午");
                
                if(morning > 0 || afternoon > 0) {
                    // 更新挂号页面的日期下拉框
                    if(ui_DateDropdown) {
                        lv_dropdown_set_selected(ui_DateDropdown, found_index);
                        // 触发事件以更新剩余号源显示
                        lv_event_send(ui_DateDropdown, LV_EVENT_VALUE_CHANGED, NULL);
                    }
                    // 返回挂号页面
                    _ui_screen_change(&ui_yuyueguahao2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao2_screen_init);
                } else {
                    printf("[Calendar] Date %s has no remaining slots\n", clicked_date_str);
                }
            } else {
                printf("[Calendar] Date %s is not in appointment range\n", clicked_date_str);
            }
        }
    }
}

static void ui_event_close_button(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        // 返回上一屏
        _ui_screen_change(&ui_yuyueguahao2, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_yuyueguahao2_screen_init);
    }
}

void ui_doctor_popup_set_data(const char *department, const char *doctor)
{
    if (department == NULL || doctor == NULL) return;
    
    snprintf(g_current_department, sizeof(g_current_department), "%s", department);
    snprintf(g_current_doctor, sizeof(g_current_doctor), "%s", doctor);
    
    // 更新医生姓名和职称
    if (ui_doctor_name_label)
    {
        lv_label_set_text_fmt(ui_doctor_name_label, "医生：%s", doctor);
    }
    if (ui_doctor_title_label)
    {
        lv_label_set_text(ui_doctor_title_label, "职称：主任医师");
    }
    if (ui_doctor_intro_label)
    {
        const char *intro = appointment_catalog_get_doctor_intro(department, doctor);
        if (intro && intro[0] != '\0')
        {
            lv_label_set_text(ui_doctor_intro_label, intro);
        }
        else
        {
            lv_label_set_text(ui_doctor_intro_label, "暂无详细简介。该医生在相关领域拥有多年临床经验，擅长各类常见病及疑难杂症的诊断与治疗，深受患者信赖。");
        }
    }
    
    // 设置日历高亮日期（动态计算未来7天内有号的日期）
    if (ui_calendar)
    {
        static lv_calendar_date_t highlighted_days[APPOINTMENT_DATE_OPTION_COUNT];
        int highlight_count = 0;
        
        for(int i = 0; i < APPOINTMENT_DATE_OPTION_COUNT; i++) {
            char date_str[16];
            appointment_catalog_get_date_text(i, date_str, sizeof(date_str));
            
            int morning = appointment_catalog_get_remaining_slots(department, doctor, date_str, "上午");
            int afternoon = appointment_catalog_get_remaining_slots(department, doctor, date_str, "下午");
            
            if(morning > 0 || afternoon > 0) {
                int y, m, d;
                if(sscanf(date_str, "%d-%d-%d", &y, &m, &d) == 3) {
                    highlighted_days[highlight_count].year = y;
                    highlighted_days[highlight_count].month = m;
                    highlighted_days[highlight_count].day = d;
                    highlight_count++;
                }
            }
        }

        lv_calendar_set_highlighted_dates(ui_calendar, highlighted_days, highlight_count);
        
        // 设置今日日期和显示月份
        time_t now = time(NULL);
        struct tm *local_tm = localtime(&now);
        lv_calendar_set_today_date(ui_calendar, local_tm->tm_year + 1900, local_tm->tm_mon + 1, local_tm->tm_mday);
        lv_calendar_set_showed_date(ui_calendar, local_tm->tm_year + 1900, local_tm->tm_mon + 1);
    }
    
    // 更新主任医生列表
    if (ui_chief_doctors_label)
    {
        lv_label_set_text(ui_chief_doctors_label, "专家团队成员：\n- 张仲景 (首席)\n- 华佗 (名誉顾问)\n- 孙思邈 (科室主任)");
    }
}

void ui_doctor_popup_screen_init(void)
{
    ui_doctor_popup = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_doctor_popup, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_doctor_popup, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_doctor_popup, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_doctor_popup, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_doctor_popup, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 标题
    lv_obj_t *title = lv_label_create(ui_doctor_popup);
    lv_obj_set_width(title, LV_SIZE_CONTENT);
    lv_obj_set_height(title, LV_SIZE_CONTENT);
    lv_obj_set_x(title, 0);
    lv_obj_set_y(title, 15);
    lv_obj_set_align(title, LV_ALIGN_TOP_MID);
    lv_label_set_text(title, "医生详情");
    lv_obj_set_style_text_color(title, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(title, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 主面板
    lv_obj_t *panel = lv_obj_create(ui_doctor_popup);
    lv_obj_set_width(panel, 700);
    lv_obj_set_height(panel, 400);
    lv_obj_set_align(panel, LV_ALIGN_CENTER);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(panel, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(panel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 医生姓名
    ui_doctor_name_label = lv_label_create(panel);
    lv_obj_set_width(ui_doctor_name_label, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_doctor_name_label, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_doctor_name_label, 20);
    lv_obj_set_y(ui_doctor_name_label, 20);
    lv_label_set_text(ui_doctor_name_label, "医生：");
    lv_obj_set_style_text_font(ui_doctor_name_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_doctor_name_label, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 医生职称
    ui_doctor_title_label = lv_label_create(panel);
    lv_obj_set_width(ui_doctor_title_label, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_doctor_title_label, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_doctor_title_label, 250);
    lv_obj_set_y(ui_doctor_title_label, 20);
    lv_label_set_text(ui_doctor_title_label, "职称：");
    lv_obj_set_style_text_font(ui_doctor_title_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_doctor_title_label, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 日历标题
    lv_obj_t *calendar_title = lv_label_create(panel);
    lv_obj_set_x(calendar_title, 20);
    lv_obj_set_y(calendar_title, 60);
    lv_label_set_text(calendar_title, "出诊日历 (高亮日期有号)：");
    lv_obj_set_style_text_font(calendar_title, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(calendar_title, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);

    // 日历组件
    ui_calendar = lv_calendar_create(panel);
    lv_obj_set_size(ui_calendar, 240, 240);
    lv_obj_set_x(ui_calendar, 20);
    lv_obj_set_y(ui_calendar, 90);
    lv_obj_add_event_cb(ui_calendar, calendar_event_handler, LV_EVENT_ALL, NULL);
    lv_obj_set_style_text_font(ui_calendar, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 为日历添加头部
    lv_calendar_header_arrow_create(ui_calendar);

    // 专家团队列表
    lv_obj_t *chief_title = lv_label_create(panel);
    lv_obj_set_x(chief_title, 320);
    lv_obj_set_y(chief_title, 60);
    lv_label_set_text(chief_title, "所属专家团队：");
    lv_obj_set_style_text_font(chief_title, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(chief_title, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    
    ui_chief_doctors_label = lv_label_create(panel);
    lv_obj_set_width(ui_chief_doctors_label, 300);
    lv_obj_set_height(ui_chief_doctors_label, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_chief_doctors_label, 320);
    lv_obj_set_y(ui_chief_doctors_label, 90);
    lv_label_set_text(ui_chief_doctors_label, "");
    lv_obj_set_style_text_font(ui_chief_doctors_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_chief_doctors_label, lv_color_hex(0x2C3E50), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_long_mode(ui_chief_doctors_label, LV_LABEL_LONG_WRAP);

    // 医生简介区域（底部）
    lv_obj_t *intro_box = lv_obj_create(panel);
    lv_obj_set_width(intro_box, 660);
    lv_obj_set_height(intro_box, 80);
    lv_obj_set_x(intro_box, 20);
    lv_obj_set_y(intro_box, 300);
    lv_obj_set_style_bg_color(intro_box, lv_color_hex(0xE8F0FE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(intro_box, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(intro_box, lv_color_hex(0xADC6FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(intro_box, LV_OBJ_FLAG_SCROLLABLE);

    ui_doctor_intro_label = lv_label_create(intro_box);
    lv_obj_set_width(ui_doctor_intro_label, 640);
    lv_obj_set_height(ui_doctor_intro_label, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_doctor_intro_label, LV_ALIGN_CENTER);
    lv_label_set_text(ui_doctor_intro_label, "请选择医生后查看简介");
    lv_obj_set_style_text_font(ui_doctor_intro_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_doctor_intro_label, lv_color_hex(0x2C3E50), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_long_mode(ui_doctor_intro_label, LV_LABEL_LONG_WRAP);
    
    // 关闭/返回按钮
    ui_close_button = lv_btn_create(ui_doctor_popup);
    lv_obj_set_width(ui_close_button, 100);
    lv_obj_set_height(ui_close_button, 45);
    lv_obj_set_x(ui_close_button, 0);
    lv_obj_set_y(ui_close_button, -15);
    lv_obj_set_align(ui_close_button, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_style_bg_color(ui_close_button, lv_color_hex(0x6CB6F3), LV_PART_MAIN | LV_STATE_DEFAULT);
    
    lv_obj_t *close_label = lv_label_create(ui_close_button);
    lv_obj_set_align(close_label, LV_ALIGN_CENTER);
    lv_label_set_text(close_label, "返回");
    lv_obj_set_style_text_font(close_label, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    lv_obj_add_event_cb(ui_close_button, ui_event_close_button, LV_EVENT_ALL, NULL);
}

void ui_doctor_popup_screen_destroy(void)
{
    if (ui_doctor_popup)
        lv_obj_del(ui_doctor_popup);
    
    ui_doctor_popup = NULL;
    ui_doctor_name_label = NULL;
    ui_doctor_title_label = NULL;
    ui_doctor_intro_label = NULL;
    ui_calendar = NULL;
    ui_chief_doctors_label = NULL;
    ui_close_button = NULL;
}
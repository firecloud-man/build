#include "../ui.h"

lv_obj_t *ui_exit = NULL;

static lv_timer_t *exit_timer = NULL;

static void exit_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    // 销毁UI并退出程序
    ui_destroy();
    printf("[Exit] 程序正在退出...\n");
    exit(0);
}

void ui_exit_screen_init(void)
{
    // 如果屏幕已存在，先销毁
    if (ui_exit) {
        lv_obj_del(ui_exit);
        ui_exit = NULL;
    }
    
    // 如果定时器已存在，先删除
    if (exit_timer != NULL) {
        lv_timer_del(exit_timer);
        exit_timer = NULL;
    }
    
    ui_exit = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_exit, LV_OBJ_FLAG_SCROLLABLE);
    
    // 设置白色背景
    lv_obj_set_style_bg_color(ui_exit, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_exit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 创建中央容器
    lv_obj_t *center_container = lv_obj_create(ui_exit);
    lv_obj_remove_style_all(center_container);
    lv_obj_set_width(center_container, LV_SIZE_CONTENT);
    lv_obj_set_height(center_container, LV_SIZE_CONTENT);
    lv_obj_set_align(center_container, LV_ALIGN_CENTER);
    lv_obj_clear_flag(center_container, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    
    // 创建"任务结束"标签
    lv_obj_t *label = lv_label_create(center_container);
    lv_label_set_text(label, "任务结束");
    lv_obj_set_style_text_color(label, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(label, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    
    // 创建定时器，3秒后退出
    exit_timer = lv_timer_create(exit_timer_cb, 3000, NULL);
}

void ui_exit_screen_destroy(void)
{
    if (exit_timer != NULL)
    {
        lv_timer_del(exit_timer);
        exit_timer = NULL;
    }
    
    if (ui_exit)
        lv_obj_del(ui_exit);
    
    ui_exit = NULL;
}
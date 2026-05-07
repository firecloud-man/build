#include "../ui.h"

/* 全局UI对象声明 */
lv_obj_t *ui_yuyuequhao2 = NULL; // 预约取号页面主容器
lv_obj_t *ui_Label21 = NULL;     // 页面标题标签
lv_obj_t *ui_Panel5 = NULL;      // 内容面板
lv_obj_t *ui_Label22 = NULL;     // “您的号码:”提示标签
lv_obj_t *ui_Button5 = NULL;     // 确认按钮
lv_obj_t *ui_Label24 = NULL;     // 按钮文字标签
lv_obj_t *ui_Label23 = NULL;     // 号码显示标签（居中）

/**
 * @brief 确认按钮事件回调
 * @note 点击后返回主页
 */
void ui_event_Button5(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_CLICKED)
    {
        _ui_screen_change(&ui_Home, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_Home_screen_init);
    }
}

/**
 * @brief 初始化预约取号页面
 * @note 创建号码展示及确认界面，用于显示预约号码并等待用户确认
 */
void ui_yuyuequhao2_screen_init(void)
{
    // 创建主页面容器
    ui_yuyuequhao2 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_yuyuequhao2, LV_OBJ_FLAG_SCROLLABLE); // 禁用滚动
    // 设置背景渐变：从浅蓝色到更浅的蓝色，垂直方向渐变
    lv_obj_set_style_bg_color(ui_yuyuequhao2, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_yuyuequhao2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_yuyuequhao2, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_yuyuequhao2, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建页面标题
    ui_Label21 = lv_label_create(ui_yuyuequhao2);
    lv_obj_set_width(ui_Label21, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label21, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label21, 0);
    lv_obj_set_y(ui_Label21, 15);
    lv_obj_set_align(ui_Label21, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label21, "预约取号");
    lv_obj_set_style_text_color(ui_Label21, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label21, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label21, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建内容面板
    ui_Panel5 = lv_obj_create(ui_yuyuequhao2);
    lv_obj_set_width(ui_Panel5, 635);
    lv_obj_set_height(ui_Panel5, 368);
    lv_obj_set_align(ui_Panel5, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel5, LV_OBJ_FLAG_SCROLLABLE); // 禁用滚动
    // 设置面板样式：圆角、渐变背景、白色边框
    lv_obj_set_style_radius(ui_Panel5, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel5, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Panel5, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui_Panel5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui_Panel5, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Panel5, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Panel5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Panel5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Panel5, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建“您的号码:”提示标签
    ui_Label22 = lv_label_create(ui_Panel5);
    lv_obj_set_width(ui_Label22, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label22, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label22, -185);
    lv_obj_set_y(ui_Label22, 40);
    lv_obj_set_align(ui_Label22, LV_ALIGN_TOP_MID);
    lv_label_set_text(ui_Label22, "您的号码");
    lv_obj_set_style_text_color(ui_Label22, lv_color_hex(0x1722C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label22, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label22, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建确认按钮
    ui_Button5 = lv_btn_create(ui_Panel5);
    lv_obj_set_width(ui_Button5, 100);
    lv_obj_set_height(ui_Button5, 50);
    lv_obj_set_x(ui_Button5, 0);
    lv_obj_set_y(ui_Button5, -10);
    lv_obj_set_align(ui_Button5, LV_ALIGN_BOTTOM_MID);
    lv_obj_add_flag(ui_Button5, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button5, LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Button5, lv_color_hex(0x6CB6F3), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建按钮文字标签
    ui_Label24 = lv_label_create(ui_Button5);
    lv_obj_set_width(ui_Label24, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label24, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label24, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label24, "确认");
    lv_obj_set_style_text_font(ui_Label24, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 创建号码显示标签（居中，大字体）
    ui_Label23 = lv_label_create(ui_yuyuequhao2);
    lv_obj_set_width(ui_Label23, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label23, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label23, LV_ALIGN_CENTER);
    lv_obj_set_style_text_font(ui_Label23, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 注册按钮事件
    lv_obj_add_event_cb(ui_Button5, ui_event_Button5, LV_EVENT_ALL, NULL);
}

/**
 * @brief 销毁预约取号页面
 * @note 释放页面资源，防止内存泄漏
 */
void ui_yuyuequhao2_screen_destroy(void)
{
    if (ui_yuyuequhao2)
        lv_obj_del(ui_yuyuequhao2);

    // 清空所有指针，防止野指针
    ui_yuyuequhao2 = NULL;
    ui_Label21 = NULL;
    ui_Panel5 = NULL;
    ui_Label22 = NULL;
    ui_Button5 = NULL;
    ui_Label24 = NULL;
    ui_Label23 = NULL;
}
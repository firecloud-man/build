#include "../ui.h"

lv_obj_t *ui_jiazai = NULL;
lv_obj_t *ui_Panel3 = NULL;
lv_obj_t *ui_Label18 = NULL;
lv_obj_t *ui_Bar1 = NULL;
lv_obj_t *ui_Tips = NULL;
lv_obj_t *ui_Label25 = NULL;

static char g_loading_status_text[64] = "加载中";
static char g_loading_tips_text[192] = "请保管好您的随身物品";
static int g_loading_show_print = 0;

static void ui_jiazai_apply_config(void)
{
    if (ui_Label18 != NULL)
    {
        lv_label_set_text(ui_Label18, g_loading_status_text);
    }
    if (ui_Tips != NULL)
    {
        lv_label_set_text(ui_Tips, g_loading_tips_text);
    }
    if (ui_Label25 != NULL)
    {
        if (g_loading_show_print)
        {
            _ui_flag_modify(ui_Label25, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
            _ui_flag_modify(ui_Label18, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
        }
        else
        {
            _ui_flag_modify(ui_Label25, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
            _ui_flag_modify(ui_Label18, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
        }
    }
}

void ui_jiazai_configure(const char *status_text, const char *tips_text, int show_print)
{
    snprintf(g_loading_status_text, sizeof(g_loading_status_text), "%s", (status_text != NULL) ? status_text : "加载中");
    snprintf(g_loading_tips_text, sizeof(g_loading_tips_text), "%s", (tips_text != NULL) ? tips_text : "请保管好您的随身物品");
    g_loading_show_print = show_print;
    ui_jiazai_apply_config();
}

void ui_jiazai_screen_init(void)
{
    ui_jiazai = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_jiazai, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_jiazai, lv_color_hex(0x97EBFC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_jiazai, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_jiazai, lv_color_hex(0xD3F6F9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_jiazai, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Panel3 = lv_obj_create(ui_jiazai);
    lv_obj_set_width(ui_Panel3, 635);
    lv_obj_set_height(ui_Panel3, 368);
    lv_obj_set_align(ui_Panel3, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel3, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel3, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel3, lv_color_hex(0xB0CAF8), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Panel3, lv_color_hex(0xBDD0F0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui_Panel3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui_Panel3, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Panel3, LV_GRAD_DIR_HOR, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Panel3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Panel3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Panel3, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label18 = lv_label_create(ui_Panel3);
    lv_obj_set_width(ui_Label18, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label18, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label18, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label18, "加载中");
    lv_obj_add_flag(ui_Label18, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_text_color(ui_Label18, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label18, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label18, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Bar1 = lv_bar_create(ui_Panel3);
    lv_obj_set_width(ui_Bar1, 393);
    lv_obj_set_height(ui_Bar1, 23);
    lv_obj_set_x(ui_Bar1, 0);
    lv_obj_set_y(ui_Bar1, 78);
    lv_obj_set_align(ui_Bar1, LV_ALIGN_CENTER);
    lv_obj_set_style_anim_time(ui_Bar1, 1000, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Bar1, lv_color_hex(0x5A7AF1), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Bar1, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);

    ui_Tips = lv_label_create(ui_Panel3);
    lv_obj_set_width(ui_Tips, 540);
    lv_obj_set_height(ui_Tips, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Tips, 0);
    lv_obj_set_y(ui_Tips, -128);
    lv_obj_set_align(ui_Tips, LV_ALIGN_CENTER);
    lv_label_set_long_mode(ui_Tips, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui_Tips, "请保管好您的随身物品");
    lv_obj_set_style_text_align(ui_Tips, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Tips, &HYZH, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label25 = lv_label_create(ui_Panel3);
    lv_obj_set_width(ui_Label25, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label25, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label25, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label25, "正在打印报告");
    lv_obj_add_flag(ui_Label25, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_text_color(ui_Label25, lv_color_hex(0x0055FF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_Label25, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Label25, ui_font_title_freetype, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_jiazai_apply_config();
}

void ui_jiazai_screen_destroy(void)
{
    if (ui_jiazai)
        lv_obj_del(ui_jiazai);

    ui_jiazai = NULL;
    ui_Panel3 = NULL;
    ui_Label18 = NULL;
    ui_Bar1 = NULL;
    ui_Tips = NULL;
    ui_Label25 = NULL;
}

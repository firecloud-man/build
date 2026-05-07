#ifndef UI_JIAZAI_H
#define UI_JIAZAI_H

#ifdef __cplusplus
extern "C"
{
#endif

    extern void ui_jiazai_screen_init(void);
    extern void ui_jiazai_screen_destroy(void);
    extern void ui_jiazai_configure(const char *status_text, const char *tips_text, int show_print);
    extern lv_obj_t *ui_jiazai;
    extern lv_obj_t *ui_Panel3;
    extern lv_obj_t *ui_Label18;
    extern lv_obj_t *ui_Bar1;
    extern lv_obj_t *ui_Tips;
    extern lv_obj_t *ui_Label25;

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

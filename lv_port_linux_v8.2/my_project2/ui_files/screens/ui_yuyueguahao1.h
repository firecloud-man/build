#ifndef UI_YUYUEGUAHAO1_H
#define UI_YUYUEGUAHAO1_H

#ifdef __cplusplus
extern "C"
{
#endif

    extern void ui_yuyueguahao1_screen_init(void);
    extern void ui_yuyueguahao1_screen_destroy(void);
    extern lv_obj_t *ui_yuyueguahao1;
    extern void ui_event_Image1(lv_event_t *e);
    extern lv_obj_t *ui_Image1;
    extern lv_obj_t *ui_Label1;
    extern lv_obj_t *ui_Panel1;
    extern void ui_event_xingming(lv_event_t *e);
    extern lv_obj_t *ui_xingming;
    extern void ui_event_shenfenzheng(lv_event_t *e);
    extern lv_obj_t *ui_shenfenzheng;
    extern lv_obj_t *ui_Label9;
    extern void ui_event_Button1(lv_event_t *e);
    extern lv_obj_t *ui_Button1;
    extern lv_obj_t *ui_Label11;
    extern void ui_event_Keyboard1(lv_event_t *e);
    extern lv_obj_t *ui_Keyboard1;
    extern char patient_name_txt1[32];
    extern char id_number_txt1[19];

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

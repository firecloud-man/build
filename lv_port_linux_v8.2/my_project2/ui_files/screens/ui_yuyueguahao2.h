#ifndef UI_YUYUEGUAHAO2_H
#define UI_YUYUEGUAHAO2_H

#ifdef __cplusplus
extern "C"
{
#endif

    extern void ui_yuyueguahao2_screen_init(void);
    extern void ui_yuyueguahao2_screen_destroy(void);
    extern void ui_yuyueguahao2_set_force_today_mode(int enable);
    extern lv_obj_t *ui_yuyueguahao2;
    extern void ui_event_Image9(lv_event_t *e);
    extern lv_obj_t *ui_Image9;
    extern lv_obj_t *ui_Label14;
    extern lv_obj_t *ui_Panel2;
    extern lv_obj_t *ui_Label13;
    extern lv_obj_t *ui_Label15;
    extern lv_obj_t *ui_TimeDropsown;
    extern lv_obj_t *ui_DoctorDropsown;
    extern void ui_event_Button3(lv_event_t *e);
    extern lv_obj_t *ui_Button3;
    extern lv_obj_t *ui_Label16;
    extern lv_obj_t *ui_DepartmentDropdown;
    extern lv_obj_t *ui_ModeDropdown;
    extern lv_obj_t *ui_DateDropdown;

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

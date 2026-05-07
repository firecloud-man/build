#ifndef UI_DOCTOR_POPUP_H
#define UI_DOCTOR_POPUP_H

#ifdef __cplusplus
extern "C"
{
#endif

    extern void ui_doctor_popup_screen_init(void);
    extern void ui_doctor_popup_screen_destroy(void);
    extern lv_obj_t *ui_doctor_popup;
    
    // 医生信息显示
    extern lv_obj_t *ui_doctor_name_label;
    extern lv_obj_t *ui_doctor_title_label;
    extern lv_obj_t *ui_doctor_intro_label;
    
    // 排班表格
    extern lv_obj_t *ui_schedule_table;
    
    // 主任医生列表
    extern lv_obj_t *ui_chief_doctors_label;
    
    // 按钮
    extern lv_obj_t *ui_close_button;
    
    // 设置医生数据
    extern void ui_doctor_popup_set_data(const char *department, const char *doctor);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
// (1)、头文件包含
#include <unistd.h>                     // Linux系统调用                
#include <pthread.h>                    // 线程支持 --- 系统编程
#include <time.h>                       // 时间函数
#include <sys/time.h>                   // 系统时间
#include <signal.h>                     // 信号处理
#include <stdlib.h>                     // exit函数

#include "lv_drivers/display/fbdev.h"   // 显示驱动(FrameBuffer)
#include "lv_drivers/indev/evdev.h"     // 输入设备驱动(evdev)

#include "lvgl/lvgl.h"                  // LVGL核心库
#include "lvgl/examples/lv_examples.h"  // LVGL示例库
#include "lvgl/demos/lv_demos.h"        // LVGL演示程序

#include "my_project2/ui_files/ui.h"
#include "my_project2/my_network/server/thread_pool.h"
#include "my_project2/my_network/client/client.h"

// 全局变量声明
thread_pool_t *g_thread_pool = NULL;


// (2)、宏定义声明
#define DISP_BUF_SIZE (128 * 1024)

// 全局退出标志
static volatile int g_exit_requested = 0;

// 信号处理函数
static void signal_handler(int sig)
{
    (void)sig;
    g_exit_requested = 1;
}

// (2)、函数声明
static void hal_init(void);
uint32_t custom_tick_get(void);

// (4)、主函数
int main(void)
{
    // 1、初始化LVGL库
    lv_init();

    // 2、初始化硬件抽象层
    hal_init();


    // 3、创建业务界面
    // a、以下 LVGL 官方示例保留为注释参考，正式业务入口直接加载项目 UI
    //  lv_example_switch_1();
    //  lv_example_calendar_1();
    //  lv_example_btnmatrix_2();
    //  lv_example_checkbox_1();
    //  lv_example_colorwheel_1();
    //  lv_example_chart_6();
    //  lv_example_table_2();
    //  lv_example_scroll_2();
    //  lv_example_textarea_1();
    //  lv_example_msgbox_1();
    //  lv_example_dropdown_2();
    //  lv_example_btn_1();
    //  lv_example_scroll_1();
    //  lv_example_tabview_1();
    //  lv_example_tabview_1();
    //  lv_example_flex_3();
    //  lv_example_label_1();

    // b、使用的是lv_demos的LVGLLVGL演示程序
    //  lv_demo_benchmark();
    //  lv_demo_keypad_encoder();
    //  lv_demo_music();
    //  lv_demo_stress();
	//  lv_demo_widgets();

    // c、自己写的库
    ui_init();

    // 注册广播监听定时器
    extern void network_monitor_task(lv_timer_t * t);
    lv_timer_create(network_monitor_task, 500, NULL);

    // d、连接医疗后台服务器
    printf("[Main] 正在尝试连接后台服务器 (192.168.5.179:8888)...\n");
    g_server_fd = client_connect("192.168.5.179", 8888);
    if (g_server_fd == -1) {
        printf("[Main] 警告：无法连接到后台服务器，程序将运行在离线模式。\n");
    }

    // 注册信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 4、主循环 --- 处理LVGL任务
    while(!g_exit_requested) 
    {
        lv_timer_handler();     // 处理LVGL定时器和任务
        usleep(5 * 1000);       // 休眠5ms(约200FPS)
    }

    printf("[Main] 收到退出信号，正在清理资源...\n");
    
    // 告知服务器下线
    if (g_server_fd != -1) {
        printf("[Main] 正在告知服务器下线...\n");
        packet_t exit_pkg;
        memset(&exit_pkg, 0, sizeof(exit_pkg));
        exit_pkg.opt = OPT_EXIT;
        send_pkg(g_server_fd, &exit_pkg);
        close_net(g_server_fd);
        g_server_fd = -1;
    }

    // 销毁 UI
    printf("[Main] 正在销毁 UI 资源...\n");
    ui_destroy();
    
    // 给 LVGL 一个处理最后销毁任务的机会
    lv_timer_handler();

    // 销毁全局线程池
    if (g_thread_pool) {
        printf("[Main] 正在销毁线程池...\n");
        thread_pool_destroy(&g_thread_pool, 1); // 优雅退出
    }

    printf("[Main] 程序退出。\n");
    return 0;
}


// (4)、硬件抽象层初始化函数
/**
 * @brief 硬件抽象层初始化
 * @note  初始化输出设备驱动(SDL2代替了)、输入设备驱动(鼠标(滚动，位置)、键盘)
 * @param None
 * @retv  None
*/
static void hal_init(void)
{

    // 1、显示部分(显示屏)
    fbdev_init();

    // a、创建显示缓冲区
    static lv_color_t buf[DISP_BUF_SIZE];
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, DISP_BUF_SIZE);

    // b、配置显示驱动
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf   = &disp_buf;
    disp_drv.flush_cb   = fbdev_flush;
    disp_drv.hor_res    = 800;
    disp_drv.ver_res    = 480;
    lv_disp_drv_register(&disp_drv);


    // 2、输入部分(触摸屏、鼠标)
    evdev_init();

    // a、配置触摸屏驱动
    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1); /*Basic initialization*/
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;
    indev_drv_1.read_cb = evdev_read;
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);

    // b、注释掉的鼠标光标图标位置(配置鼠标驱动)
    // /*Set a cursor for the mouse*/
    // LV_IMG_DECLARE(mouse_cursor_icon)
    // lv_obj_t * cursor_obj = lv_img_create(lv_scr_act()); /*Create an image object for the cursor */
    // lv_img_set_src(cursor_obj, &mouse_cursor_icon);           /*Set the image source*/
    // lv_indev_set_cursor(mouse_indev, cursor_obj);             /*Connect the image  object to the driver*/

}


// (5)、硬件抽象层初始化函数
/**
 * @brief 自定义时间函数
 * @note  提供从程序启动开始的毫秒数、用于LVGL的动画的定时器系统、需要在lv_conf.h中配置LV_TICK_CUSTOM_SYS_TIME_EXPR
 * @param None
 * @retv  None
 * 
*/
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }
    
    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}


#include "../ui.h"
#include <stdio.h>
#include <sys/socket.h>
#include "../../my_network/client/client.h"

static lv_obj_t * broadcast_obj = NULL;
static lv_timer_t * broadcast_timer = NULL;

static void broadcast_close_cb(lv_timer_t * t) {
    if(broadcast_obj) {
        lv_obj_del(broadcast_obj);
        broadcast_obj = NULL;
    }
    broadcast_timer = NULL;
}

void ui_show_broadcast_message(const char * msg) {
    // 如果已经有广播正在显示，先删除旧的
    if(broadcast_obj) {
        lv_obj_del(broadcast_obj);
        broadcast_obj = NULL;
    }
    if(broadcast_timer) {
        lv_timer_del(broadcast_timer);
        broadcast_timer = NULL;
    }

    // 创建一个横幅放在屏幕顶部
    broadcast_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(broadcast_obj, LV_PCT(100), 70);
    lv_obj_set_style_bg_color(broadcast_obj, lv_color_hex(0xE74C3C), 0); // 红色
    lv_obj_set_style_bg_opa(broadcast_obj, LV_OPA_90, 0);
    lv_obj_align(broadcast_obj, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_border_width(broadcast_obj, 0, 0);
    lv_obj_set_style_radius(broadcast_obj, 0, 0);
    
    lv_obj_t * label = lv_label_create(broadcast_obj);
    lv_label_set_text(label, msg);
    lv_obj_set_style_text_font(label, &HYZH, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_center(label);
    
    // 让消息滚动
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_width(label, LV_PCT(90));

    // 15秒后自动关闭
    broadcast_timer = lv_timer_create(broadcast_close_cb, 15000, NULL);
    lv_timer_set_repeat_count(broadcast_timer, 1);
}

// 网络监听任务实现
void network_monitor_task(lv_timer_t * t) {
    (void)t;
    if (g_server_fd == -1) return;

    packet_t pkg;
    // 使用 MSG_DONTWAIT 和 MSG_PEEK 检查是否有数据
    ssize_t n = recv(g_server_fd, &pkg, sizeof(packet_t), MSG_DONTWAIT | MSG_PEEK);
    
    if (n == sizeof(packet_t)) {
        if (pkg.opt == OPT_BROADCAST) {
            // 正式读走
            recv(g_server_fd, &pkg, sizeof(packet_t), 0);
            printf("[Client] 收到全局广播: %s\n", pkg.fname);
            ui_show_broadcast_message(pkg.fname);
        } else {
            // 如果不是广播，可能是正常的请求响应。
            // 这里我们不做处理，让 request_weather 等函数去读走它。
            // 这种设计在单连接异步模式下会有竞争风险，但简单场景可行。
        }
    }
}

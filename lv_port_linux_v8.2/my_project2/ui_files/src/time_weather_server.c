#include "../inc/time_weather_server.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "../inc/time_weather_client.h"

#define WEATHER_REFRESH_INTERVAL_SEC 600
#define TIME_REFRESH_INTERVAL_SEC 60

static pthread_mutex_t g_status_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_status_thread;
static int g_service_started = 0;
static int g_stop_requested = 0;
static time_t g_last_weather_refresh = 0;
static time_t g_last_time_refresh = 0;
static time_t g_base_unix_seconds = 0;
static time_t g_base_local_seconds = 0;
static int g_time_ready = 0;
static int g_weather_ready = 0;
static char g_time_text[64] = "广州时间: 同步中...";
static char g_weather_text[64] = "天气: 同步中...";
static char g_title_text[32] = "易松通医疗挂号系统";

static void format_beijing_time_text(time_t utc_seconds, char *out_text, size_t out_size)
{
    struct tm beijing_tm;
    time_t beijing_seconds = utc_seconds + 8 * 3600;

    if (out_text == NULL || out_size == 0)
    {
        return;
    }

    memset(&beijing_tm, 0, sizeof(beijing_tm));
#if defined(_WIN32)
    gmtime_s(&beijing_tm, &beijing_seconds);
#else
    gmtime_r(&beijing_seconds, &beijing_tm);
#endif
    strftime(out_text, out_size, "广州时间: %Y-%m-%d %H:%M:%S", &beijing_tm);
}

static void format_weather_text(const seniverse_weather_info_t *weather_info, char *out_text, size_t out_size)
{
    if (out_text == NULL || out_size == 0)
    {
        return;
    }

    if (weather_info != NULL && weather_info->success)
    {
        snprintf(out_text, out_size, "天气: %s %s°C", weather_info->weather_text, weather_info->temperature);
    }
    else if (weather_info != NULL && strstr(weather_info->error_message, "API_KEY") != NULL)
    {
        snprintf(out_text, out_size, "天气: API密钥缺失");
    }
    else
    {
        snprintf(out_text, out_size, "天气: 不可用");
    }
}

static void refresh_time_cache(void)
{
    char time_text[64];
    time_t now_local = time(NULL);
    
    format_beijing_time_text(now_local, time_text, sizeof(time_text));

    pthread_mutex_lock(&g_status_lock);
    g_base_unix_seconds = now_local;
    g_base_local_seconds = now_local;
    g_time_ready = 1;
    g_last_time_refresh = now_local;
    snprintf(g_time_text, sizeof(g_time_text), "%s", time_text);
    pthread_mutex_unlock(&g_status_lock);
}


static void refresh_weather_cache(void)
{
    // 如果已请求停止，则跳过天气更新
    if (g_stop_requested) {
        return;
    }
    
    seniverse_weather_info_t weather_info;
    char weather_text[64];

    memset(&weather_info, 0, sizeof(weather_info));
    time_weather_client_fetch_weather(SENIVERSE_API_KEY, SENIVERSE_LOCATION, &weather_info);
    format_weather_text(&weather_info, weather_text, sizeof(weather_text));

    pthread_mutex_lock(&g_status_lock);
    g_weather_ready = weather_info.success;
    g_last_weather_refresh = time(NULL);
    snprintf(g_weather_text, sizeof(g_weather_text), "%s", weather_text);
    
    // 服务器交互打印：体现接收到的客户端信息
    if (weather_info.success) {
        printf("\n[Server Interaction] Successfully fetched data from client/API:\n");
        printf("  - Location: %s\n", weather_info.location_name);
        printf("  - 天气: %s\n", weather_info.weather_text);
        printf("  - Temp: %s°C\n", weather_info.temperature);
        printf("  - Last Update: %s\n", weather_info.last_update);
    } else {
        printf("\n[Server Interaction] Failed to receive data: %s\n", weather_info.error_message);
    }

    if (!g_time_ready && weather_info.success && weather_info.last_update[0] != '\0')
    {
        snprintf(g_time_text, sizeof(g_time_text), "广州时间: %.19s", weather_info.last_update);
    }
    pthread_mutex_unlock(&g_status_lock);
}

static void *time_weather_server_thread(void *arg)
{
    (void)arg;

    while (!g_stop_requested)
    {
        time_t now = time(NULL);

        if (g_last_time_refresh == 0 || (now - g_last_time_refresh) >= TIME_REFRESH_INTERVAL_SEC)
        {
            refresh_time_cache();
        }

        if (g_last_weather_refresh == 0 || (now - g_last_weather_refresh) >= WEATHER_REFRESH_INTERVAL_SEC)
        {
            refresh_weather_cache();
        }

        sleep(1);
    }

    return NULL;
}

void time_weather_server_init(void)
{
    if (g_service_started)
    {
        return;
    }

    g_stop_requested = 0;
    g_last_time_refresh = 0;
    g_last_weather_refresh = 0;
    g_base_unix_seconds = 0;
    g_base_local_seconds = 0;
    g_time_ready = 0;
    g_weather_ready = 0;
    snprintf(g_time_text, sizeof(g_time_text), "广州时间: 同步中...");
    snprintf(g_weather_text, sizeof(g_weather_text), "天气: 同步中...");

    if (pthread_create(&g_status_thread, NULL, time_weather_server_thread, NULL) == 0)
    {
        g_service_started = 1;
    }
}

void time_weather_server_deinit(void)
{
    if (!g_service_started)
    {
        return;
    }

    g_stop_requested = 1;
    pthread_join(g_status_thread, NULL);
    g_service_started = 0;
}

void time_weather_server_refresh_weather(void)
{
    printf("[Weather] 手动刷新触发...\n");
    pthread_mutex_lock(&g_status_lock);
    snprintf(g_weather_text, sizeof(g_weather_text), "天气: 正在刷新...");
    pthread_mutex_unlock(&g_status_lock);
    refresh_weather_cache();
}


void time_weather_server_get_snapshot(home_status_snapshot_t *snapshot)

{
    time_t now_local;
    time_t current_utc;

    if (snapshot == NULL)
    {
        return;
    }

    memset(snapshot, 0, sizeof(*snapshot));

    pthread_mutex_lock(&g_status_lock);
    snprintf(snapshot->title_text, sizeof(snapshot->title_text), "%s", g_title_text);
    snprintf(snapshot->weather_text, sizeof(snapshot->weather_text), "%s", g_weather_text);
    snapshot->weather_ready = g_weather_ready;
    snapshot->time_ready = g_time_ready;

    if (g_time_ready)
    {
        now_local = time(NULL);
        current_utc = g_base_unix_seconds + (now_local - g_base_local_seconds);
        format_beijing_time_text(current_utc, snapshot->time_text, sizeof(snapshot->time_text));
    }
    else
    {
        snprintf(snapshot->time_text, sizeof(snapshot->time_text), "%s", g_time_text);
    }
    pthread_mutex_unlock(&g_status_lock);
}

#ifndef TIME_WEATHER_CLIENT_H
#define TIME_WEATHER_CLIENT_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stddef.h>
#include <time.h>

#define SENIVERSE_HTTP_HOST "api.seniverse.com"
#define SENIVERSE_HTTP_PATH "/v3/weather/now.json"
#define SENIVERSE_HTTP_VERSION "HTTP/1.1"

#define BEIJING_TIME_PRIMARY_HOST "api.m.taobao.com"
#define BEIJING_TIME_PRIMARY_PATH "/rest/api3.do?api=mtop.common.getTimestamp"
#define BEIJING_TIME_BACKUP_HOST "worldtimeapi.org"
#define BEIJING_TIME_BACKUP_PATH "/api/timezone/Asia/Shanghai"

#ifndef SENIVERSE_API_KEY
#define SENIVERSE_API_KEY "SAewqnjWlC7dvMLfL"
#endif

#ifndef SENIVERSE_LOCATION
#define SENIVERSE_LOCATION "guangzhou"
#endif

/* 配置说明：
 * 1. 获取心知天气API密钥：https://seniverse.com/
 * 2. 编译时定义：-DSENIVERSE_API_KEY=\"your_key_here\" -DSENIVERSE_LOCATION=\"your_city\"
 * 3. 或直接修改上述宏定义。
 * 当前默认使用 forecast 项目中的测试密钥（可能有效）。
 */

typedef struct
{
    int success;
    char location_name[32];
    char weather_text[32];
    char temperature[16];
    char last_update[40];
    char error_message[96];
} seniverse_weather_info_t;

typedef struct
{
    int success;
    time_t unix_seconds;
    char datetime_text[40];
    char source_host[64];
    char error_message[96];
} beijing_time_info_t;

int time_weather_client_http_get(const char *host, const char *path, char *response_body, size_t body_size, int *status_code);
int time_weather_client_fetch_weather(const char *api_key, const char *location, seniverse_weather_info_t *weather_info);
int time_weather_client_fetch_beijing_time(beijing_time_info_t *time_info);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif

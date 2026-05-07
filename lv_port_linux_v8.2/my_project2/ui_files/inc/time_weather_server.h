#ifndef TIME_WEATHER_SERVER_H
#define TIME_WEATHER_SERVER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stddef.h>

typedef struct
{
    char title_text[32];
    char time_text[64];
    char weather_text[64];
    int time_ready;
    int weather_ready;
} home_status_snapshot_t;

void time_weather_server_init(void);
void time_weather_server_deinit(void);
void time_weather_server_get_snapshot(home_status_snapshot_t *snapshot);
void time_weather_server_refresh_weather(void);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif

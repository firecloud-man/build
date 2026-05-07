#include "../inc/time_weather_client.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>


#include "../../../../cJSON.h"

#define HTTP_PORT 80
#define HTTP_TIMEOUT_SEC 2
#define HTTP_RAW_BUFFER_SIZE 16384
#define HTTP_HEADER_BUFFER_SIZE 1024

static void safe_copy(char *dest, size_t dest_size, const char *src)
{
    if (dest == NULL || dest_size == 0)
    {
        return;
    }

    if (src == NULL)
    {
        dest[0] = '\0';
        return;
    }

    snprintf(dest, dest_size, "%s", src);
}

static char *find_header_end(char *response)
{
    char *header_end = strstr(response, "\r\n\r\n");
    if (header_end != NULL)
    {
        return header_end + 4;
    }

    header_end = strstr(response, "\n\n");
    if (header_end != NULL)
    {
        return header_end + 2;
    }

    return NULL;
}

static const char *find_case_insensitive(const char *haystack, const char *needle)
{
    size_t needle_len;
    size_t i;

    if (haystack == NULL || needle == NULL)
    {
        return NULL;
    }

    needle_len = strlen(needle);
    if (needle_len == 0)
    {
        return haystack;
    }

    for (i = 0; haystack[i] != '\0'; ++i)
    {
        size_t j = 0;
        while (needle[j] != '\0' && haystack[i + j] != '\0' && tolower((unsigned char)haystack[i + j]) == tolower((unsigned char)needle[j]))
        {
            ++j;
        }

        if (j == needle_len)
        {
            return haystack + i;
        }
    }

    return NULL;
}

static int response_is_chunked(const char *headers)
{
    return find_case_insensitive(headers, "Transfer-Encoding: chunked") != NULL;
}

static int dechunk_http_body(const char *chunked_body, char *body_out, size_t out_size)
{
    const char *cursor = chunked_body;
    size_t written = 0;

    if (chunked_body == NULL || body_out == NULL || out_size == 0)
    {
        return -1;
    }

    while (*cursor != '\0')
    {
        unsigned int chunk_size = 0;
        int matched = 0;

        matched = sscanf(cursor, "%x", &chunk_size);
        if (matched != 1)
        {
            return -1;
        }

        while (*cursor != '\0' && *cursor != '\n')
        {
            ++cursor;
        }
        if (*cursor == '\n')
        {
            ++cursor;
        }

        if (chunk_size == 0)
        {
            break;
        }

        if (written + chunk_size >= out_size)
        {
            return -1;
        }

        memcpy(body_out + written, cursor, chunk_size);
        written += chunk_size;
        cursor += chunk_size;

        if (cursor[0] == '\r' && cursor[1] == '\n')
        {
            cursor += 2;
        }
        else if (cursor[0] == '\n')
        {
            cursor += 1;
        }
    }

    body_out[written] = '\0';
    return 0;
}

static void url_encode_simple(const char *src, char *dest, size_t dest_size)
{
    static const char hex_chars[] = "0123456789ABCDEF";
    size_t si = 0;
    size_t di = 0;

    if (dest == NULL || dest_size == 0)
    {
        return;
    }

    if (src == NULL)
    {
        dest[0] = '\0';
        return;
    }

    while (src[si] != '\0' && di + 4 < dest_size)
    {
        unsigned char ch = (unsigned char)src[si++];

        if (isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~')
        {
            dest[di++] = (char)ch;
        }
        else
        {
            dest[di++] = '%';
            dest[di++] = hex_chars[(ch >> 4) & 0x0F];
            dest[di++] = hex_chars[ch & 0x0F];
        }
    }

    dest[di] = '\0';
}

static int parse_http_status_code(const char *response)
{
    int status_code = -1;

    if (response == NULL)
    {
        return -1;
    }

    if (sscanf(response, "HTTP/%*s %d", &status_code) == 1)
    {
        return status_code;
    }

    return -1;
}

static int open_http_socket(const char *host)
{
    struct hostent *server_host = NULL;
    struct sockaddr_in server_addr;
    struct timeval timeout;
    int client_fd = -1;

    server_host = gethostbyname(host);
    if (server_host == NULL)
    {
        return -1;
    }

    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0)
    {
        return -1;
    }

    timeout.tv_sec = HTTP_TIMEOUT_SEC;
    timeout.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(HTTP_PORT);
    memcpy(&server_addr.sin_addr.s_addr, server_host->h_addr, (size_t)server_host->h_length);

    if (connect(client_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        close(client_fd);
        return -1;
    }

    return client_fd;
}

int time_weather_client_http_get(const char *host, const char *path, char *response_body, size_t body_size, int *status_code)
{
    char request[1024];
    char raw_response[HTTP_RAW_BUFFER_SIZE];
    char *body_start = NULL;
    int client_fd;
    int total_received = 0;
    int received;

    if (host == NULL || path == NULL || response_body == NULL || body_size == 0)
    {
        return -1;
    }

    response_body[0] = '\0';
    if (status_code != NULL)
    {
        *status_code = -1;
    }

    client_fd = open_http_socket(host);
    if (client_fd < 0)
    {
        return -1;
    }

    snprintf(request, sizeof(request),
             "GET %s %s\r\n"
             "Host: %s\r\n"
             "User-Agent: LVGL-Medical-Terminal/1.0\r\n"
             "Accept: application/json\r\n"
             "Connection: close\r\n"
             "\r\n",
             path, SENIVERSE_HTTP_VERSION, host);

    if (send(client_fd, request, strlen(request), 0) < 0)
    {
        close(client_fd);
        return -1;
    }

    memset(raw_response, 0, sizeof(raw_response));
    while ((received = recv(client_fd, raw_response + total_received, (int)(sizeof(raw_response) - (size_t)total_received - 1), 0)) > 0)
    {
        total_received += received;
        if ((size_t)total_received >= sizeof(raw_response) - 1)
        {
            break;
        }
    }
    close(client_fd);

    if (total_received <= 0)
    {
        return -1;
    }

    raw_response[total_received] = '\0';

    if (status_code != NULL)
    {
        *status_code = parse_http_status_code(raw_response);
    }

    body_start = find_header_end(raw_response);
    if (body_start == NULL)
    {
        return -1;
    }

    if (response_is_chunked(raw_response))
    {
        if (dechunk_http_body(body_start, response_body, body_size) != 0)
        {
            return -1;
        }
    }
    else
    {
        snprintf(response_body, body_size, "%s", body_start);
    }

    return 0;
}

static int parse_iso_datetime_to_epoch(const char *datetime_text, time_t *unix_seconds)
{
    int year, month, day, hour, minute, second;
    int tz_hour = 0;
    int tz_minute = 0;
    char sign = '+';
    struct tm tm_time;
    time_t utc_seconds;

    if (datetime_text == NULL || unix_seconds == NULL)
    {
        return -1;
    }

    if (sscanf(datetime_text, "%d-%d-%dT%d:%d:%d%c%d:%d",
               &year, &month, &day, &hour, &minute, &second, &sign, &tz_hour, &tz_minute) < 7)
    {
        return -1;
    }

    memset(&tm_time, 0, sizeof(tm_time));
    tm_time.tm_year = year - 1900;
    tm_time.tm_mon = month - 1;
    tm_time.tm_mday = day;
    tm_time.tm_hour = hour;
    tm_time.tm_min = minute;
    tm_time.tm_sec = second;

#if defined(_WIN32)
    utc_seconds = _mkgmtime(&tm_time);
#else
    utc_seconds = timegm(&tm_time);
#endif
    if (utc_seconds == (time_t)-1)
    {
        return -1;
    }

    if (sign == '+')
    {
        utc_seconds -= (time_t)(tz_hour * 3600 + tz_minute * 60);
    }
    else if (sign == '-')
    {
        utc_seconds += (time_t)(tz_hour * 3600 + tz_minute * 60);
    }

    *unix_seconds = utc_seconds;
    return 0;
}

int time_weather_client_fetch_weather(const char *api_key, const char *location, seniverse_weather_info_t *weather_info)
{
    char key_encoded[128];
    char location_encoded[128];
    char path[512];
    char response_body[8192];
    int status_code = -1;
    cJSON *root = NULL;
    cJSON *results = NULL;
    cJSON *result0 = NULL;
    cJSON *location_obj = NULL;
    cJSON *now_obj = NULL;
    cJSON *name_item = NULL;
    cJSON *text_item = NULL;
    cJSON *temp_item = NULL;
    cJSON *update_item = NULL;

    if (weather_info == NULL)
    {
        return -1;
    }

    memset(weather_info, 0, sizeof(*weather_info));
    safe_copy(weather_info->error_message, sizeof(weather_info->error_message), "weather request not started");

    if (api_key == NULL || api_key[0] == '\0')
    {
        safe_copy(weather_info->error_message, sizeof(weather_info->error_message), "SENIVERSE_API_KEY not configured");
        return -1;
    }

    url_encode_simple(api_key, key_encoded, sizeof(key_encoded));
    url_encode_simple(location != NULL ? location : SENIVERSE_LOCATION, location_encoded, sizeof(location_encoded));
    snprintf(path, sizeof(path), "%s?key=%s&location=%s&language=zh-Hans&unit=c", SENIVERSE_HTTP_PATH, key_encoded, location_encoded);

    if (time_weather_client_http_get(SENIVERSE_HTTP_HOST, path, response_body, sizeof(response_body), &status_code) != 0)
    {
        safe_copy(weather_info->error_message, sizeof(weather_info->error_message), "weather http request failed");
        return -1;
    }

    if (status_code != 200)
    {
        snprintf(weather_info->error_message, sizeof(weather_info->error_message), "weather http status %d", status_code);
        return -1;
    }

    root = cJSON_Parse(response_body);
    if (root == NULL)
    {
        safe_copy(weather_info->error_message, sizeof(weather_info->error_message), "weather json parse failed");
        return -1;
    }

    results = cJSON_GetObjectItemCaseSensitive(root, "results");
    result0 = cJSON_IsArray(results) ? cJSON_GetArrayItem(results, 0) : NULL;
    location_obj = result0 != NULL ? cJSON_GetObjectItemCaseSensitive(result0, "location") : NULL;
    now_obj = result0 != NULL ? cJSON_GetObjectItemCaseSensitive(result0, "now") : NULL;
    name_item = location_obj != NULL ? cJSON_GetObjectItemCaseSensitive(location_obj, "name") : NULL;
    text_item = now_obj != NULL ? cJSON_GetObjectItemCaseSensitive(now_obj, "text") : NULL;
    temp_item = now_obj != NULL ? cJSON_GetObjectItemCaseSensitive(now_obj, "temperature") : NULL;
    update_item = result0 != NULL ? cJSON_GetObjectItemCaseSensitive(result0, "last_update") : NULL;

    if (!cJSON_IsString(text_item) || !cJSON_IsString(temp_item))
    {
        cJSON_Delete(root);
        safe_copy(weather_info->error_message, sizeof(weather_info->error_message), "weather json missing fields");
        return -1;
    }

    weather_info->success = 1;
    safe_copy(weather_info->location_name, sizeof(weather_info->location_name), cJSON_IsString(name_item) ? name_item->valuestring : "Beijing");
    safe_copy(weather_info->weather_text, sizeof(weather_info->weather_text), text_item->valuestring);
    safe_copy(weather_info->temperature, sizeof(weather_info->temperature), temp_item->valuestring);
    safe_copy(weather_info->last_update, sizeof(weather_info->last_update), cJSON_IsString(update_item) ? update_item->valuestring : "");
    weather_info->error_message[0] = '\0';

    cJSON_Delete(root);
    return 0;
}

static int fetch_beijing_time_from_taobao(beijing_time_info_t *time_info)
{
    char response_body[4096];
    int status_code = -1;
    cJSON *root = NULL;
    cJSON *data_obj = NULL;
    cJSON *timestamp_item = NULL;
    long long timestamp_ms = 0;

    if (time_weather_client_http_get(BEIJING_TIME_PRIMARY_HOST, BEIJING_TIME_PRIMARY_PATH, response_body, sizeof(response_body), &status_code) != 0)
    {
        return -1;
    }

    if (status_code != 200)
    {
        return -1;
    }

    root = cJSON_Parse(response_body);
    if (root == NULL)
    {
        return -1;
    }

    data_obj = cJSON_GetObjectItemCaseSensitive(root, "data");
    timestamp_item = data_obj != NULL ? cJSON_GetObjectItemCaseSensitive(data_obj, "t") : NULL;
    if (!cJSON_IsString(timestamp_item))
    {
        cJSON_Delete(root);
        return -1;
    }

    timestamp_ms = atoll(timestamp_item->valuestring);
    time_info->success = 1;
    time_info->unix_seconds = (time_t)(timestamp_ms / 1000);
    safe_copy(time_info->datetime_text, sizeof(time_info->datetime_text), timestamp_item->valuestring);
    safe_copy(time_info->source_host, sizeof(time_info->source_host), BEIJING_TIME_PRIMARY_HOST);
    time_info->error_message[0] = '\0';

    cJSON_Delete(root);
    return 0;
}

static int fetch_beijing_time_from_worldtimeapi(beijing_time_info_t *time_info)
{
    char response_body[4096];
    int status_code = -1;
    cJSON *root = NULL;
    cJSON *datetime_item = NULL;
    time_t unix_seconds = 0;

    if (time_weather_client_http_get(BEIJING_TIME_BACKUP_HOST, BEIJING_TIME_BACKUP_PATH, response_body, sizeof(response_body), &status_code) != 0)
    {
        return -1;
    }

    if (status_code != 200)
    {
        return -1;
    }

    root = cJSON_Parse(response_body);
    if (root == NULL)
    {
        return -1;
    }

    datetime_item = cJSON_GetObjectItemCaseSensitive(root, "datetime");
    if (!cJSON_IsString(datetime_item) || parse_iso_datetime_to_epoch(datetime_item->valuestring, &unix_seconds) != 0)
    {
        cJSON_Delete(root);
        return -1;
    }

    time_info->success = 1;
    time_info->unix_seconds = unix_seconds;
    safe_copy(time_info->datetime_text, sizeof(time_info->datetime_text), datetime_item->valuestring);
    safe_copy(time_info->source_host, sizeof(time_info->source_host), BEIJING_TIME_BACKUP_HOST);
    time_info->error_message[0] = '\0';

    cJSON_Delete(root);
    return 0;
}

int time_weather_client_fetch_beijing_time(beijing_time_info_t *time_info)
{
    if (time_info == NULL)
    {
        return -1;
    }

    memset(time_info, 0, sizeof(*time_info));
    safe_copy(time_info->error_message, sizeof(time_info->error_message), "time request not started");

    if (fetch_beijing_time_from_taobao(time_info) == 0)
    {
        return 0;
    }

    if (fetch_beijing_time_from_worldtimeapi(time_info) == 0)
    {
        return 0;
    }

    safe_copy(time_info->error_message, sizeof(time_info->error_message), "all beijing time sources failed");
    return -1;
}

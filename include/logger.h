#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include <stdarg.h>
#include <string.h>

// =========================
// 配置
// =========================

#ifndef LOG_ENABLE_DEBUG
#define LOG_ENABLE_DEBUG 1
#endif

#ifndef LOG_NTP_TIMEOUT_MS
#define LOG_NTP_TIMEOUT_MS 10000
#endif

// =========================
// 时间状态
// =========================

extern bool g_time_synced;

// =========================
// 时间初始化（关键）
// =========================

inline bool log_time_init(
    const char *ntp1 = "pool.ntp.org",
    const char *ntp2 = "time.nist.gov",
    long gmtOffset_sec = 8 * 3600,
    int daylightOffset_sec = 0)
{
    configTime(gmtOffset_sec, daylightOffset_sec, ntp1, ntp2);

    struct tm timeinfo;
    uint32_t start = millis();

    while (millis() - start < LOG_NTP_TIMEOUT_MS)
    {
        if (getLocalTime(&timeinfo))
        {
            g_time_synced = true;
            return true;
        }
        delay(100);
    }

    g_time_synced = false;
    return false;
}

// =========================
// 文件名处理
// =========================

inline const char *log_get_filename(const char *path)
{
    const char *file = strrchr(path, '/');
    if (file)
        return file + 1;

    file = strrchr(path, '\\');
    if (file)
        return file + 1;

    return path;
}

// =========================
// 获取时间字符串
// =========================

inline void log_get_time(char *buf, size_t len)
{
    if (g_time_synced)
    {
        struct timeval tv;
        gettimeofday(&tv, nullptr);

        time_t now = tv.tv_sec;
        struct tm timeinfo;
        localtime_r(&now, &timeinfo);

        snprintf(
            buf,
            len,
            "%04d-%02d-%02d %02d:%02d:%02d.%03ld",
            timeinfo.tm_year + 1900,
            timeinfo.tm_mon + 1,
            timeinfo.tm_mday,
            timeinfo.tm_hour,
            timeinfo.tm_min,
            timeinfo.tm_sec,
            tv.tv_usec / 1000);
    }
    else
    {
        snprintf(
            buf,
            len,
            "NO_TIME %.3f",
            millis() / 1000.0);
    }
}

// =========================
// 主日志函数
// =========================

inline void log_printf(
    const char *level,
    const char *file,
    int line,
    const char *fmt,
    ...)
{
    char time_buf[48];
    log_get_time(time_buf, sizeof(time_buf));

    printf(
        "[%s][%s][%s:%d] ",
        time_buf,
        level,
        log_get_filename(file),
        line);

    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    // Serial.println();
}

// =========================
// 宏
// =========================

#define LOGI(fmt, ...) log_printf("I", __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOGW(fmt, ...) log_printf("W", __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOGE(fmt, ...) log_printf("E", __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#if LOG_ENABLE_DEBUG
#define LOGD(fmt, ...) log_printf("D", __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#else
#define LOGD(...)
#endif
#pragma once

#define LOG_LEVEL_ERR 1
#define LOG_LEVEL_INF 2
#define LOG_LEVEL_DBG 3

#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_INF
#endif

void log_write(const char *level, const char *function, int line, const char *format, ...);

#define LOG_WRITE(required_level, label, ...)                         \
    do                                                               \
    {                                                                \
        if (LOG_LEVEL >= (required_level))                            \
        {                                                            \
            log_write((label), __func__, __LINE__, __VA_ARGS__);       \
        }                                                            \
    } while (0)

#define LOG_ERR(...) LOG_WRITE(LOG_LEVEL_ERR, "err", __VA_ARGS__)
#define LOG_INF(...) LOG_WRITE(LOG_LEVEL_INF, "inf", __VA_ARGS__)
#define LOG_DBG(...) LOG_WRITE(LOG_LEVEL_DBG, "dbg", __VA_ARGS__)

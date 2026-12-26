/**
 * Copyright (c) 2020 rxi
 *
 * This library is free software; you can redistribute it and/or modify it
 * under the terms of the MIT license. See `log.c` for details.
 */

#ifndef LOG_H
#define LOG_H

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include <time.h>
#include <DefineLibCommon.h>

#include <mutex>
#include <cstdint>
#include <string>
#include <vector>

#define LOG_VERSION "0.1.0"


struct log_Event{
  va_list ap;
  const char *fmt;
  const char *file;
  struct tm *time = nullptr;
  void *udata;
  int line;
  const char *funName;
  int level;
} ;

typedef void (*log_LogFn)(log_Event *ev);
typedef void (*log_LockFn)(bool lock, void *udata);

enum { LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR };

#define log_debug(...) log_log(LOG_DEBUG, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define log_info(...)  log_log(LOG_INFO,  __FILE__, __LINE__, __func__, __VA_ARGS__)
#define log_warn(...)  log_log(LOG_WARN,  __FILE__, __LINE__, __func__, __VA_ARGS__)
#define log_error(...) log_log(LOG_ERROR, __FILE__, __LINE__, __func__, __VA_ARGS__)

const char* log_level_string(int level);
COMMON_DLL void log_set_lock(log_LockFn fn, void *udata);
COMMON_DLL void log_set_level(int level);
COMMON_DLL void log_set_quiet(bool enable);
COMMON_DLL int log_add_callback(log_LogFn fn, void *udata, int level);
COMMON_DLL int log_add_fp(FILE *fp, int level);

COMMON_DLL void log_log(int level, const char *file, int line, const char *funName, const char *fmt, ...);

/**日志信息单例：收集每条日志的时间/级别/位置/内容，
 *  供 UI 日志面板展示或后续日志文件落盘使用。*/
class COMMON_DLL ELog
{
public:
    /**字段与 ImGUILog::LogLine 对应。*/
    struct LogLine
    {
        std::string time;
        std::string level;
        std::string location;
        std::string message;
    };

    /**获取全局唯一实例。*/
    static ELog* instance();

    /**追加一条日志(线程安全)。*/
    void addLog(const LogLine& line);
    /**获取全部日志快照(线程安全)。*/
    std::vector<LogLine> getLogs() const;
    /**获取日志条数(线程安全)。*/
    size_t getLogCount() const;
    /**获取日志代际号(线程安全): clearLogs 后递增, 供按需重绘判断日志是否变化。*/
    uint64_t getGeneration() const;
    /**增量同步日志到 out(线程安全)：
     *  generation/count 为调用方上次同步记录的状态；只在有新日志时追加，
     *  若期间发生过 clearLogs(代际变化)则清空 out 并全量重新同步。*/
    void syncLogs(uint64_t& generation, size_t& count,
                  std::vector<LogLine>& out) const;
    /**清空全部日志(线程安全)。*/
    void clearLogs();

private:
    ELog();
    ~ELog();
    ELog(const ELog&) = delete;
    ELog& operator=(const ELog&) = delete;
    /**通过 log_LogFn 回调机制接收 log_log 的日志。*/
    static void logCallback(log_Event* ev);

    mutable std::mutex m_mutex;
    std::vector<LogLine> m_logLines;
    uint64_t m_generation = 0;
};

#endif

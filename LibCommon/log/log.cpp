/*
 * Copyright (c) 2020 rxi
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include <log/log.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <mutex>     // 内置日志锁(见 log_log 的说明)

#define MAX_CALLBACKS 32

typedef struct {
    log_LogFn fn;
    void *udata;
    int level;
} Callback;

static struct {
    void *udata;
    log_LockFn lock;
    int level;
    bool quiet;
    Callback callbacks[MAX_CALLBACKS];
} L;

static const char *level_strings[] = {
    "DEBUG", "INFO", "WARN", "ERROR"
};

#ifdef LOG_USE_COLOR
static const char *level_colors[] = {
    "\x1b[36m", "\x1b[32m", "\x1b[33m", "\x1b[31m"
};
#endif

/**内置的日志锁。
 *
 * 为什么必须有: 日志是**跨线程**使用的(3dxml 解析 worker / Poly 线程池 / 主线程都会写),
 * 而一条日志要分多次写(前缀 fprintf + 正文 vfprintf + 换行), 外部又从未调用 log_set_lock
 * ⇒ 两个线程的行会相互穿插成"混合行"。
 * 混合行既妨碍排障, 也会让靠 grep 行数断言的用例偶发失败。
 *
 * 口径: 本锁是兜底, 外部若用 log_set_lock 装了锁, lock()/unlock() 照旧生效(两者叠加)。
 * 用 recursive_mutex: 回调在锁内再次写日志或注册回调时不会自锁死。*/
static std::recursive_mutex& internal_log_mutex()
{
    static std::recursive_mutex m;
    return m;
}

// ========== 标准回调函数 ==========

static void stdout_callback(log_Event *ev) {
    char buf[16];
    buf[strftime(buf, sizeof(buf), "%H:%M:%S", ev->time)] = '\0';
#ifdef LOG_USE_COLOR
    fprintf(
            ev->udata, "%s %s%-5s\x1b[0m \x1b[90m%s:%d %s:\x1b[0m ",
            buf, level_colors[ev->level], level_strings[ev->level],
            ev->file, ev->line, ev->funName);
#else
    fprintf(
            (FILE *)ev->udata, "[%s][%-5s][%s:%d %s]: ",
            buf, level_strings[ev->level], ev->file, ev->line, ev->funName);
#endif
    vfprintf((FILE *)ev->udata, ev->fmt, ev->ap);
    fprintf((FILE *)ev->udata, "\n");
    fflush((FILE *)ev->udata);
}


static void file_callback(log_Event *ev) {
    char buf[64];
    buf[strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ev->time)] = '\0';
    fprintf(
            (FILE *)ev->udata, "%s %-5s %s:%d: ",
            buf, level_strings[ev->level], ev->file, ev->line);
    vfprintf((FILE *)ev->udata, ev->fmt, ev->ap);
    fprintf((FILE *)ev->udata, "\n");
    fflush((FILE *)ev->udata);
}


static void lock(void)   {
    if (L.lock) { L.lock(true, L.udata); }
}


static void unlock(void) {
    if (L.lock) { L.lock(false, L.udata); }
}


const char* log_level_string(int level) {
    if (level < LOG_DEBUG || level > LOG_ERROR) {
        return "UNKNOWN";
    }
    return level_strings[level];
}


void log_set_lock(log_LockFn fn, void *udata) {
    std::lock_guard<std::recursive_mutex> guard(internal_log_mutex());
    L.lock = fn;
    L.udata = udata;
}


void log_set_level(int level) {
    std::lock_guard<std::recursive_mutex> guard(internal_log_mutex());
    L.level = level;
}


void log_set_quiet(bool enable) {
    std::lock_guard<std::recursive_mutex> guard(internal_log_mutex());
    L.quiet = enable;
}


int log_add_callback(log_LogFn fn, void *udata, int level) {
    std::lock_guard<std::recursive_mutex> guard(internal_log_mutex());
    for (int i = 0; i < MAX_CALLBACKS; i++) {
        if (!L.callbacks[i].fn) {
            L.callbacks[i].fn = fn;
            L.callbacks[i].udata = udata;
            L.callbacks[i].level = level;
            return 0;
        }
    }
    return -1;
}


int log_add_fp(FILE *fp, int level) {
    return log_add_callback(file_callback, fp, level);
}


static void init_event(log_Event *ev, void *udata) {
    if (!ev->time) {
        // ⚠️ 不要把 localtime 的返回值(CRT 共享静态缓冲的指针)直接存进 ev->time:
        //    回调里可能还会再调 localtime, 把同一份缓冲覆写掉;
        //    拷进本线程私有的一份, 之后谁再调 localtime 都无影响。
        static thread_local struct tm tls_tm;
        time_t t = time(NULL);
#ifdef _WIN32
        localtime_s(&tls_tm, &t);
#else
        localtime_r(&t, &tls_tm);
#endif
        ev->time = &tls_tm;
    }
    ev->udata = udata;
}


// ========== ELog 单例实现 ==========

ELog::ELog()
{
    // 通过已有 log_LogFn 回调机制接入日志，不修改 log_log 本身。
    log_add_callback(&ELog::logCallback, this, LOG_DEBUG);
}

ELog::~ELog() = default;

ELog* ELog::instance()
{
    static ELog s_instance;
    return &s_instance;
}

void ELog::logCallback(log_Event* ev)
{
    if (ev == nullptr)
    {
        return;
    }
    ELog* self = static_cast<ELog*>(ev->udata);
    if (self == nullptr)
    {
        return;
    }

    char timeBuf[32] = {};
    if (ev->time != nullptr)
    {
        strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", ev->time);
    }

    char locationBuf[512] = {};
    snprintf(locationBuf, sizeof(locationBuf), "%s:%d %s",
             ev->file != nullptr ? ev->file : "",
             ev->line,
             ev->funName != nullptr ? ev->funName : "");

    char messageBuf[2048] = {};
    if (ev->fmt != nullptr)
    {
        va_list ap;
        va_copy(ap, ev->ap);
        vsnprintf(messageBuf, sizeof(messageBuf), ev->fmt, ap);
        va_end(ap);
    }

    LogLine line;
    line.time = timeBuf;
    line.level = log_level_string(ev->level);
    line.location = locationBuf;
    line.message = messageBuf;
    self->addLog(line);
}

void ELog::addLog(const LogLine& line)
{
    std::lock_guard<std::mutex> guard(m_mutex);
    m_logLines.push_back(line);
}

std::vector<ELog::LogLine> ELog::getLogs() const
{
    std::lock_guard<std::mutex> guard(m_mutex);
    return m_logLines;
}

size_t ELog::getLogCount() const
{
    std::lock_guard<std::mutex> guard(m_mutex);
    return m_logLines.size();
}

uint64_t ELog::getGeneration() const
{
    std::lock_guard<std::mutex> guard(m_mutex);
    return m_generation;
}

void ELog::syncLogs(uint64_t& generation, size_t& count,
                    std::vector<LogLine>& out) const
{
    std::lock_guard<std::mutex> guard(m_mutex);
    if (generation != m_generation || count > m_logLines.size())
    {
        out.clear();
        generation = m_generation;
        count = 0;
    }
    for (size_t i = count; i < m_logLines.size(); ++i)
    {
        out.push_back(m_logLines[i]);
    }
    count = m_logLines.size();
}

void ELog::clearLogs()
{
    std::lock_guard<std::mutex> guard(m_mutex);
    m_logLines.clear();
    ++m_generation;
}

namespace {
/**库加载时提前创建 ELog 单例，确保启动早于 main 的日志也能被收集。*/
struct ELogAutoRegister
{
    ELogAutoRegister()
    {
        ELog::instance();
    }
};
const ELogAutoRegister g_elogAutoRegister;
} // namespace

// ========== 核心日志函数 ==========

void log_log(int level, const char *file, int line, const char *funName, const char *fmt, ...)
{
    std::lock_guard<std::recursive_mutex> internalLock(internal_log_mutex());

    if (level < LOG_DEBUG) {
        level = LOG_DEBUG;
    } else if (level > LOG_ERROR) {
        level = LOG_ERROR;
    }

    log_Event ev;
    ev.fmt = fmt;
    ev.file = file;
    ev.line = line;
    ev.funName = funName;
    ev.level = level;

    // 提取文件名（去除路径）
    const char* fileBaseName;
    #ifdef _WIN32
    fileBaseName = strrchr(file, '\\');
    #elif __linux__
    fileBaseName = strrchr(file, '/');
    #endif
    fileBaseName = fileBaseName ? fileBaseName + 1 : file;
    ev.file = fileBaseName;

    lock();

    if (!L.quiet && level >= L.level) {
        init_event(&ev, stdout);
        va_start(ev.ap, fmt);
        stdout_callback(&ev);
        va_end(ev.ap);
    }

    for (int i = 0; i < MAX_CALLBACKS && L.callbacks[i].fn; i++) {
        Callback *cb = &L.callbacks[i];
        if (level >= cb->level) {
            init_event(&ev, cb->udata);
            va_start(ev.ap, fmt);
            cb->fn(&ev);
            va_end(ev.ap);
        }
    }

    unlock();
}

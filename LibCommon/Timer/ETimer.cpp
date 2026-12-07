#include "ETimer.h"

#include <Thread/EMainThreadPolling.h>

ETimer::ETimer() = default;

ETimer::~ETimer()
{
    stop();
}

void ETimer::setInterval(int msec)
{
    if (msec < 0)
    {
        msec = 0;
    }
    m_intervalMs.store(msec);
}

int ETimer::interval() const
{
    return m_intervalMs.load();
}

void ETimer::start(int msec)
{
    stop();

    if (msec >= 0)
    {
        setInterval(msec);
    }

    const int currentInterval = interval();
    if (currentInterval <= 0)
    {
        return;
    }

    // stop() 在定时器线程中无法 join 自身；此时不重启，避免线程对象赋值崩溃。
    if (m_thread.joinable())
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stop = false;
    }

    m_active.store(true);
    m_thread = std::thread(&ETimer::run, this);
}

void ETimer::stop()
{
    m_active.store(false);

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stop = true;
    }
    m_condition.notify_all();

    if (m_thread.joinable()
        && m_thread.get_id() != std::this_thread::get_id())
    {
        m_thread.join();
    }
}

bool ETimer::isActive() const
{
    return m_active.load();
}

void ETimer::setCallbackInMainThread(bool enable)
{
    m_callbackInMainThread.store(enable);
}

bool ETimer::isCallbackInMainThread() const
{
    return m_callbackInMainThread.load();
}

void ETimer::run()
{
    std::unique_lock<std::mutex> lock(m_mutex);

    while (!m_stop)
    {
        const int currentInterval = interval();
        if (currentInterval <= 0)
        {
            break;
        }

        if (m_condition.wait_for(
                lock,
                std::chrono::milliseconds(currentInterval),
                [this]() { return m_stop; }))
        {
            break;
        }

        EDelegateTimeout callback = timeout;
        lock.unlock();

        if (callback)
        {
            if (m_callbackInMainThread.load())
            {
                EMainThreadPolling::instance()->post(callback);
            }
            else
            {
                callback();
            }
        }

        lock.lock();
    }

    m_active.store(false);
}

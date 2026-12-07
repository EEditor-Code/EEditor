#include "EMainThreadPolling.h"

EMainThreadPolling* EMainThreadPolling::m_instance = nullptr;

EMainThreadPolling::EMainThreadPolling() = default;

EMainThreadPolling::~EMainThreadPolling() = default;

EMainThreadPolling* EMainThreadPolling::instance()
{
    if (m_instance == nullptr)
    {
        m_instance = new EMainThreadPolling();
    }
    return m_instance;
}

void EMainThreadPolling::update()
{
    if (isExitRequested())
    {
        return;
    }

    // 先取出本帧待执行任务，执行期间新投递的任务留到下一帧。
    std::deque<EDelegatePolling> tasks;
    std::vector<EDelegatePolling> pollingDelegates;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tasks.swap(m_pendingTasks);
        pollingDelegates = m_listDelegatePolling;
    }

    for (const EDelegatePolling& task : tasks)
    {
        if (isExitRequested())
        {
            return;
        }
        if (task)
        {
            task();
        }
    }

    for (const EDelegatePolling& pollingDelegate : pollingDelegates)
    {
        if (isExitRequested())
        {
            return;
        }
        if (pollingDelegate)
        {
            pollingDelegate();
        }
    }
}

void EMainThreadPolling::post(const EDelegatePolling& task)
{
    if (!task || isExitRequested())
    {
        return;
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    m_pendingTasks.push_back(task);
}

void EMainThreadPolling::requestExit()
{
    m_exitRequested.store(true);
}

bool EMainThreadPolling::isExitRequested() const
{
    return m_exitRequested.load();
}

int EMainThreadPolling::registDelegate(const EDelegatePolling& delegate)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const int index = static_cast<int>(m_listDelegatePolling.size());
    m_listDelegatePolling.push_back(delegate);
    return index;
}

void EMainThreadPolling::unregistDelegate(int index)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (index >= 0 && index < static_cast<int>(m_listDelegatePolling.size()))
    {
        // 置空而非 erase，保持其他句柄索引稳定。
        m_listDelegatePolling[static_cast<size_t>(index)] = EDelegatePolling();
    }
}

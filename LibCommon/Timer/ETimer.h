#ifndef E_TIMER_H
#define E_TIMER_H

#include <DefineLibCommon.h>
#include <Delegate/delegate.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

/**简易定时器: 按固定毫秒间隔在独立线程触发 timeout。
 *
 * timeout 在定时器线程中执行，不是主线程/UI 线程。 */
class COMMON_DLL ETimer
{
public:
    using EDelegateTimeout = EDelegate<void()>;

    ETimer();
    ~ETimer();

    /**设置定时间隔(毫秒)，下一次等待开始时生效。*/
    void setInterval(int msec);
    /**获取定时间隔(毫秒)。*/
    int interval() const;

    /**启动定时器；msec >= 0 时同时设置间隔。*/
    void start(int msec = -1);
    /**停止定时器并等待定时器线程退出。*/
    void stop();
    /**是否正在运行。*/
    bool isActive() const;

    /**是否把 timeout 投递到 EMainThreadPolling 的主线程队列（默认 true）。*/
    void setCallbackInMainThread(bool enable);
    bool isCallbackInMainThread() const;

    /**超时回调。应在 start 前设置。*/
    EDelegateTimeout timeout;

private:
    void run();

    std::atomic<int> m_intervalMs{0};
    std::atomic<bool> m_active{false};
    std::atomic<bool> m_callbackInMainThread{true};
    std::mutex m_mutex;
    std::condition_variable m_condition;
    bool m_stop = false;
    std::thread m_thread;
};

#endif // E_TIMER_H

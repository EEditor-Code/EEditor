#ifndef E_MAIN_THREAD_POLLING_H
#define E_MAIN_THREAD_POLLING_H

#include <DefineLibCommon.h>
#include <Delegate/delegate.h>

#include <atomic>
#include <deque>
#include <mutex>
#include <vector>

using EDelegatePolling = EDelegate<void()>;

/**主线程任务投递器/轮询器。
 *
 * 任意线程可调用 post() 投递任务；主线程在事件循环中周期调用 update()
 * 执行任务和已注册的轮询委托。 */
class COMMON_DLL EMainThreadPolling
{
public:
    ~EMainThreadPolling();

    static EMainThreadPolling* instance();

    /**主线程调用: 执行已投递任务和轮询委托。*/
    void update();

    /**任意线程调用: 投递一个主线程任务。*/
    void post(const EDelegatePolling& task);

    /**请求主线程循环退出。*/
    void requestExit();
    /**是否已请求退出。*/
    bool isExitRequested() const;

    /**注册周期轮询委托，返回用于注销的句柄。*/
    int registDelegate(const EDelegatePolling& delegate);
    /**注销周期轮询委托。*/
    void unregistDelegate(int index);

private:
    EMainThreadPolling();

    static EMainThreadPolling* m_instance;

    std::atomic<bool> m_exitRequested{false};
    std::mutex m_mutex;
    std::deque<EDelegatePolling> m_pendingTasks;
    std::vector<EDelegatePolling> m_listDelegatePolling;
};

#endif // E_MAIN_THREAD_POLLING_H

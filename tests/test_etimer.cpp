#include "test_etimer.h"
#include "test_check.h"

#include <atomic>
#include <chrono>
#include <thread>

#include <Timer/ETimer.h>
#include <Thread/EMainThreadPolling.h>

namespace
{

class TimerListener
{
public:
    void onTimeout()
    {
        count.fetch_add(1);
        lastThreadId = std::this_thread::get_id();
    }

    std::atomic<int> count{0};
    std::thread::id lastThreadId;
};

} // namespace

void testETimerMainThreadCallback();

void testETimer()
{
    ETimer timer;
    TimerListener listener;
    timer.timeout = EBind<&TimerListener::onTimeout>(&listener);
    timer.setCallbackInMainThread(false);
    CHECK(!timer.isCallbackInMainThread());

    CHECK(!timer.isActive());
    CHECK(timer.interval() == 0);

    timer.setInterval(10);
    CHECK(timer.interval() == 10);

    timer.start();
    CHECK(timer.isActive());

    const auto deadline = std::chrono::steady_clock::now()
                        + std::chrono::seconds(2);
    while (listener.count.load() < 3
           && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    CHECK(listener.count.load() >= 3);

    timer.stop();
    CHECK(!timer.isActive());
    CHECK(listener.lastThreadId != std::this_thread::get_id());

    const int stoppedCount = listener.count.load();
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    CHECK(listener.count.load() == stoppedCount);

    timer.start(5);
    CHECK(timer.isActive());
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    timer.stop();
    CHECK(listener.count.load() > stoppedCount);

    timer.start(0);
    CHECK(!timer.isActive());

    testETimerMainThreadCallback();
}

void testETimerMainThreadCallback()
{
    EMainThreadPolling* polling = EMainThreadPolling::instance();
    polling->update();  // 清空此前可能存在的投递任务

    ETimer timer;
    TimerListener listener;
    timer.timeout = EBind<&TimerListener::onTimeout>(&listener);
    CHECK(timer.isCallbackInMainThread());

    timer.start(5);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    CHECK(listener.count.load() == 0);  // 未 update 前不执行

    const std::thread::id mainThreadId = std::this_thread::get_id();
    const auto deadline = std::chrono::steady_clock::now()
                        + std::chrono::seconds(2);
    while (listener.count.load() == 0
           && std::chrono::steady_clock::now() < deadline)
    {
        polling->update();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    CHECK(listener.count.load() > 0);
    CHECK(listener.lastThreadId == mainThreadId);

    timer.stop();
    CHECK(!timer.isActive());
    polling->update();
}

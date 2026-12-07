#include "test_emainthreadpolling.h"
#include "test_check.h"

#include <atomic>
#include <thread>

#include <Thread/EMainThreadPolling.h>

namespace
{

class PollingListener
{
public:
    void onTask()
    {
        ++count;
        lastThreadId = std::this_thread::get_id();
    }

    std::atomic<int> count{0};
    std::thread::id lastThreadId;
};

void testPostRunsOnMainThread()
{
    EMainThreadPolling* polling = EMainThreadPolling::instance();
    PollingListener listener;
    const EDelegatePolling task = EBind<&PollingListener::onTask>(&listener);

    std::thread worker([polling, task]()
    {
        polling->post(task);
    });
    worker.join();

    CHECK(listener.count.load() == 0);

    const std::thread::id mainThreadId = std::this_thread::get_id();
    polling->update();

    CHECK(listener.count.load() == 1);
    CHECK(listener.lastThreadId == mainThreadId);
}

void testRegisteredPollingDelegate()
{
    EMainThreadPolling* polling = EMainThreadPolling::instance();
    PollingListener listener;

    const int handle = polling->registDelegate(
        EBind<&PollingListener::onTask>(&listener));

    polling->update();
    CHECK(listener.count.load() == 1);

    polling->update();
    CHECK(listener.count.load() == 2);

    polling->unregistDelegate(handle);
    polling->update();
    CHECK(listener.count.load() == 2);
}

void testPostedTasksKeepOrder()
{
    EMainThreadPolling* polling = EMainThreadPolling::instance();
    PollingListener listener;
    const EDelegatePolling first = EBind<&PollingListener::onTask>(&listener);

    polling->post(first);
    polling->post(first);
    polling->update();

    CHECK(listener.count.load() == 2);
}

} // namespace

void testEMainThreadPolling()
{
    testPostRunsOnMainThread();
    testRegisteredPollingDelegate();
    testPostedTasksKeepOrder();
}

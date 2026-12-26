#include "test_eid.h"
#include "test_check.h"

#include <algorithm>
#include <thread>
#include <vector>

#include <Node/EID.h>
#include <Node/ENode.h>

namespace
{

void testMonotonic()
{
    const int first = EID::generateId();
    const int second = EID::generateId();

    CHECK(first > 0);
    CHECK(second == first + 1);
}

void testEnsureNextIdAbove()
{
    const int current = EID::generateId();
    const int threshold = current + 1000;

    EID::ensureNextIdAbove(threshold);

    const int next = EID::generateId();
    CHECK(next > threshold);

    EID::ensureNextIdAbove(-1);
    EID::ensureNextIdAbove(0);
}

void testENodeUsesEID()
{
    const int threshold = EID::generateId() + 100;

    EID::ensureNextIdAbove(threshold);

    ENodePtr item(new ENode());
    CHECK(item->getId() > threshold);
}

void testThreadSafety()
{
    constexpr int threadCount = 4;
    constexpr int idsPerThread = 1000;

    std::vector<int> ids(threadCount * idsPerThread);
    std::vector<std::thread> threads;
    threads.reserve(threadCount);

    for (int t = 0; t < threadCount; ++t)
    {
        threads.emplace_back([&ids, t, idsPerThread]()
        {
            for (int i = 0; i < idsPerThread; ++i)
            {
                ids[t * idsPerThread + i] = EID::generateId();
            }
        });
    }

    for (std::thread& thread : threads)
    {
        thread.join();
    }

    std::sort(ids.begin(), ids.end());
    CHECK(std::adjacent_find(ids.begin(), ids.end()) == ids.end());
    CHECK(ids.front() > 0);
}

} // namespace

void testEID()
{
    testMonotonic();
    testEnsureNextIdAbove();
    testENodeUsesEID();
    testThreadSafety();
}

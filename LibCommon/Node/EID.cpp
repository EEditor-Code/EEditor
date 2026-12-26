#include "EID.h"

#include <limits>

std::atomic<int> EID::s_nextId{1};

int EID::generateId()
{
    return s_nextId.fetch_add(1);
}

void EID::resetIdCounter()
{
    s_nextId.store(1);
}

void EID::ensureNextIdAbove(int maxId)
{
    if (maxId < 0 || maxId == std::numeric_limits<int>::max())
    {
        return;
    }

    const int desired = maxId + 1;
    int current = s_nextId.load();
    while (current < desired
           && !s_nextId.compare_exchange_weak(current, desired))
    {
    }
}

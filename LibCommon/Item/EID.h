#ifndef E_ID_H
#define E_ID_H

#include <DefineLibCommon.h>
#include <atomic>

/**全局单调递增 ID 生成器。线程安全。*/
class COMMON_DLL EID final
{
public:
    EID() = delete;

    /**获取下一个 ID。*/
    static int generateId();

    /**将计数器重置为 1。*/
    static void resetIdCounter();

    /**保证后续生成的 ID 严格大于 maxId。*/
    static void ensureNextIdAbove(int maxId);

private:
    static std::atomic<int> s_nextId;
};

#endif // E_ID_H

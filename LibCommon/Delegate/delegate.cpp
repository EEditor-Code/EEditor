#include <DefineLibCommon.h>

namespace detail {
// EDelegate 递增 id 计数器(单一编译单元定义, COMMON_DLL 导出:
// 所有 DLL 经导入符号共享同一计数器, 保证 delegate id 跨插件唯一)
COMMON_DLL int delegate_next_id = 0;
}  // namespace detail

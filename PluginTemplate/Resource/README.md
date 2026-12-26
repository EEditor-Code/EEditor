# PluginTemplate

EEditor 新插件的最小模板工程。

## 工程结构

- `EPluginTemplate.h/.cpp`：插件入口与生命周期
- `Nodes/ENodeDemo.*`：可被反射/序列化的示例对象
- `Resource/`：内嵌资源（图标、i18n、本说明）

## 快速开始

1. 复制本目录并重命名为 `PluginXxx`
2. 替换 `DefinePluginXxx.h` 的导出宏与 `getName()` 返回值
3. 在 `registThis()` 中调用自动生成的 `PluginXxx_registNode_autogen()`

## 生命周期

`registThis` → `beforeInitThis` → `initThis` → `afterInitThis`

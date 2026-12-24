# Plugin3DVsg

基于 **VulkanSceneGraph** 的三维视图插件（骨架阶段，功能开发中）。

## 规划

- 复用 `LibVsg` 的 `VsgSceneUtil` 单例，共享桌面 vsg 上下文
- 通过 `vsgXchange` 读取常见 3D 模型文件
- 3D 视图嵌入 `PluginUIImgui` 的 Centre 面板

## 依赖

- `LibCommon`
- `LibVsg`
- `vsg` / `vsgImGui`
- `vsgXchange`

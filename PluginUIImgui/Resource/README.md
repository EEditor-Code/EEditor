# PluginUIImgui

基于 **vsg + vsgImGui** 的 Dock 式界面插件，为 EEditor 提供主窗口与常用面板。

## 界面组成

- **菜单栏**：`File` / `Windows` / `Setting` / `Help`
- **工具栏**：新建、打开、保存等快捷按钮
- **Tree**：对象层级树（增删、复制、拖拽改父、行内重命名）
- **Property**：属性检查器
- **Log**：运行日志面板
- **Centre**：文档中央区域（多文档 tab）

## 宿主实现

- **窗口**：`vsg::Window`（sRGB）+ `vsgImGui::RenderImGui`
- **输入**：`SendEventsToImGui` + `WM_CHAR`/IME 桥
- **字体**：Roboto + Lucide 图标 + 系统 CJK 回退字体

## 依赖库

`LibCommon` · `LibVsg` · `vsg` · `vsgImGui` · `imgui_md`

> 本页内容来自 `Resource/README.md`，由 `imgui_md` 渲染。

# ImGui 面板 EUI 对象化改造方案

## 1. 背景

当前 `PluginUIImgui` 的面板结构是：

```text
ImGUIEditorLayout
├─ ImGUIHierarchyPanel
├─ ImGUIPropertyPanel
└─ ImGUILogPanel
```

`ImGUIEditorLayout::draw()` 同时负责：

1. 创建 DockSpace 宿主；
2. 构建默认三面板停靠布局；
3. 调用 Hierarchy、Property、Log 三个面板的 `draw()`。

改造后：

1. 三个面板成为 EUI 对象树中的独立节点；
2. 各面板由对应的 `EUITreeImgui`、`EUIPropertyImgui`、`EUILogImgui` 对象持有并驱动；
3. `ImGUIEditorLayout` 类删除；
4. DockSpace 宿主和默认停靠布局合并进 `ImGUIMainWindow`；
5. `ImGUIMainWindow` 成为唯一的 Win32/Vulkan/ImGui 帧与 DockSpace 宿主。

目标对象树：

```text
EUIMainWindowImgui
├─ EUIToolBarImgui
├─ EUITreeImgui
├─ EUIPropertyImgui
├─ EUILogImgui
└─ EUIMenuImgui
```

每个 `EUI*Imgui` 对象持有对应的 Ext 绘制类，并在自己的 `tick()` 中调用其 `draw()`。

---

## 2. 目标结构

```text
EUIMainWindowImgui
  └─ ImGUIMainWindow
       ├─ 帧生命周期
       ├─ DockSpace 宿主
       └─ 默认 Dock 布局

EUIMainWindowImgui 子节点
├─ EUIToolBarImgui          → ImGUIToolBar
├─ EUITreeImgui             → ImGUIHierarchyPanel
├─ EUIPropertyImgui         → ImGUIPropertyPanel
├─ EUILogImgui              → ImGUILogPanel
└─ EUIMenuImgui             → ImGUIMenu
```

职责划分：

| 层 | 职责 |
|---|---|
| `ImGUIMainWindow` | Win32/Vulkan/ImGui 帧生命周期、DockSpace 宿主、默认停靠布局 |
| `ImGUI*Panel` | 具体面板的 ImGui 绘制 |
| `EUI*Imgui` | EUI 对象树节点，持有并驱动 Ext 面板 |
| `EUIVisitorTick` | 按树遍历并触发 tick |
| `EPluginUIImgui` | 创建对象树、启动 Timer |

---

## 3. 新增 LibCommon/UI 基础类

新增：

```text
LibCommon/UI/
├─ EUITree.h/.cpp
├─ EUIProperty.h/.cpp
└─ EUILog.h/.cpp
```

三个类都继承 `EUIBase`。

### 3.1 EUILog

可以参考 EEditor2 的 `EUILog`，依赖较少：

```cpp
class COMMON_DLL EUILog : public EUIBase
{
public:
    EUILog();
    virtual ~EUILog();

    virtual void setDockWidget(void* dock);
    virtual void* getDockWidget();
    virtual void setVisible(bool visible);

protected:
    void* m_dockWidget = nullptr;
};
```

### 3.2 EUITree / EUIProperty

EEditor2 完整版本依赖：

- `EItemModel`
- `EItemEvent`
- `ECommand`
- `ECommandManager`
- 选择、删除、移动、undo/redo 等模型能力

open 当前尚未完整迁入这些模块，第一阶段使用轻量版本：

```cpp
class COMMON_DLL EUITree : public EUIBase
{
public:
    EUITree();
    virtual ~EUITree();
};

class COMMON_DLL EUIProperty : public EUIBase
{
public:
    EUIProperty();
    virtual ~EUIProperty();
};
```

后续再逐步迁入 EEditor2 的模型绑定、选择同步、删除/移动等功能。

---

## 4. 新增 PluginUIImgui/Items 包装类

新增：

```text
PluginUIImgui/Items/
├─ EUITreeImgui.h/.cpp
├─ EUIPropertyImgui.h/.cpp
└─ EUILogImgui.h/.cpp
```

### 4.1 EUITreeImgui

```cpp
class EUITreeImgui : public EUITree
{
public:
    EUITreeImgui();
    virtual ~EUITreeImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

private:
    PluginUIImgui::ImGUIHierarchyPanel m_panel;
};
```

`tick()`：

```cpp
void EUITreeImgui::tick()
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }

    m_panel.draw();
}
```

### 4.2 EUIPropertyImgui

```cpp
class EUIPropertyImgui : public EUIProperty
{
public:
    EUIPropertyImgui();
    virtual ~EUIPropertyImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

private:
    PluginUIImgui::ImGUIPropertyPanel m_panel;
};
```

`tick()`：

```cpp
if (ImGui::GetCurrentContext() != nullptr)
{
    m_panel.draw();
}
```

### 4.3 EUILogImgui

```cpp
class EUILogImgui : public EUILog
{
public:
    EUILogImgui();
    virtual ~EUILogImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

private:
    PluginUIImgui::ImGUILogPanel m_panel;
};
```

`tick()`：

```cpp
if (ImGui::GetCurrentContext() != nullptr)
{
    m_panel.draw();
}
```

三个类的 `tickBegin()` / `tickEnd()` 保持空实现。

---

## 5. 删除 ImGUIEditorLayout 并并入 ImGUIMainWindow

### 5.1 删除文件

```text
删除：
PluginUIImgui/Ext/ImGUIEditorLayout.h
PluginUIImgui/Ext/ImGUIEditorLayout.cpp
```

CMake 使用递归 glob，会自动移除旧源文件；无需额外维护文件列表。

### 5.2 ImGUIMainWindow 增加 DockSpace 职责

DockSpace 宿主和默认布局从 `ImGUIEditorLayout` 迁入 `ImGUIMainWindow::Impl`：

```cpp
struct ImGUIMainWindow::Impl
{
    ...
    void drawDockSpace();
    void buildDefaultDockLayout(ImGuiID dockId, const ImVec2& size);
};
```

`ImGUIMainWindow::Impl` 需要包含：

```cpp
#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"
#include "imgui_internal.h" // DockBuilder
```

`drawDockSpace()` 负责：

1. 读取菜单栏和工具栏高度；
2. 创建 `##EEditorDockHost`；
3. 首次运行时构建默认三面板布局；
4. 提交 `DockSpace`。

不再调用面板绘制，也不持有任何面板对象。

### 5.3 beginFrame 内部创建 DockSpace

```cpp
bool ImGUIMainWindow::Impl::beginFrame()
{
    if (!backendsInitialized || quit)
    {
        return false;
    }

    if (!processMessages())
    {
        return false;
    }

    handleResize();

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // DockSpace 必须在面板窗口提交之前创建。
    drawDockSpace();

    return true;
}
```

这样所有子节点的 `tick()` 都在 DockSpace 已经存在之后执行。

`ImGUIMainWindow` 公共接口保持不变：

```cpp
bool initialize();
bool beginFrame();
void endFrame();
void shutdown();
```

---

## 6. 修改 EUIMainWindowImgui

`EUIMainWindowImgui` 删除 `m_layout` 成员、`ImGUIEditorLayout` include 和相关绘制逻辑。

当前：

```cpp
PluginUIImgui::ImGUIMainWindow m_imguiWindow;
PluginUIImgui::ImGUIEditorLayout m_layout;
```

改为：

```cpp
PluginUIImgui::ImGUIMainWindow m_imguiWindow;
```

`tickBegin()`：

```cpp
m_imguiInitialized = m_imguiWindow.initialize();
m_imguiWindow.beginFrame();  // 内部完成 NewFrame + DockSpace
```

`tick()`：

```cpp
// 不再绘制布局，布局已由 ImGUIMainWindow::beginFrame 创建。
```

`tickEnd()`：

```cpp
m_imguiWindow.endFrame();
```

---

## 7. 调整对象树与 tick 顺序

`EPluginUIImgui::initThis()` 中按以下顺序挂载：

```cpp
m_mainWindow = new EUIMainWindowImgui();

EUIToolBarImguiPtr toolBar(new EUIToolBarImgui());
m_mainWindow->addChild(toolBar);

EUITreeImguiPtr tree(new EUITreeImgui());
m_mainWindow->addChild(tree);

EUIPropertyImguiPtr property(new EUIPropertyImgui());
m_mainWindow->addChild(property);

EUILogImguiPtr log(new EUILogImgui());
m_mainWindow->addChild(log);

EUIMenuImguiPtr menu(new EUIMenuImgui());
m_mainWindow->addChild(menu);
```

顺序：

```text
ToolBar
→ Tree
→ Property
→ Log
→ Menu
```

原因：

- `EUIMainWindowImgui::tickBegin()` 已经通过 `ImGUIMainWindow::beginFrame()` 创建 DockSpace；
- Tree/Property/Log 在 DockSpace 内绘制；
- Menu 放最后，保持菜单下拉弹层位于最上层。

---

## 8. 新的帧内调用链

```text
ETimer
→ EPluginUIImgui::onTimerTimeout
→ EUIVisitorTick::travelEItem(EUIMainWindowImgui)

   EUIMainWindowImgui::tickBegin
     → ImGUIMainWindow::beginFrame
         → processMessages
         → handleResize
         → ImGui_ImplVulkan_NewFrame
         → ImGui_ImplWin32_NewFrame
         → ImGui::NewFrame
         → drawDockSpace

   EUIToolBarImgui::tick
     → ImGUIToolBar::draw

   EUITreeImgui::tick
     → ImGUIHierarchyPanel::draw

   EUIPropertyImgui::tick
     → ImGUIPropertyPanel::draw

   EUILogImgui::tick
     → ImGUILogPanel::draw

   EUIMenuImgui::tick
     → ImGUIMenu::draw

   EUIMainWindowImgui::tickEnd
     → ImGUIMainWindow::endFrame
```

---

## 9. 影响与注意事项

### 9.1 DockSpace 创建时机

DockSpace 宿主现在在 `ImGUIMainWindow::beginFrame()` 内创建，天然早于所有子节点 `tick()`，因此 Tree/Property/Log 总能正确停靠。

### 9.2 面板状态归属

面板状态：

- Tree 的展开、选择、过滤；
- Property 的输入内容；
- Log 的过滤、滚动、自动滚动；

应随面板成员迁到各 `EUI*Imgui` 对象中。由于 EUI 对象长期存在于 UI 树中，状态自然持久化。

### 9.3 菜单栏/工具栏高度

`ImGUIMainWindow::Impl::drawDockSpace()` 依赖：

```cpp
ImGUIMenu::menuBarHeight();
ImGUIToolBar::toolbarHeight();
```

第一帧使用默认高度，后续帧使用上一帧实际高度，与当前行为一致。

### 9.4 CMake 与反射

- 删除 `ImGUIEditorLayout.*` 后，递归 glob 会自动排除旧文件；
- 新增 Items 类会被 `PluginUIImgui/CMakeLists.txt` 递归收集；
- `ee_add_reflection` 会自动扫描 `Items/*.h`，无需额外修改反射配置。

### 9.5 不要直接复制完整 EEditor2 EUITree/EUIProperty

完整版本依赖尚未迁入 open 的模型和事件模块，第一阶段只建立轻量基类即可。

### 9.6 ImGUIMainWindow 职责范围

合并后 `ImGUIMainWindow` 同时负责：

- Win32/Vulkan/ImGui 帧生命周期；
- DockSpace 宿主与默认停靠布局。

但它仍然不绘制任何具体面板，具体内容继续由各 EUI 对象负责，避免主窗口重新变成大而全的 UI 类。

---

## 10. 实施顺序

1. 在 `LibCommon/UI` 增加轻量 `EUITree`、`EUIProperty`、`EUILog`；
2. 在 `PluginUIImgui/Items` 增加 `EUITreeImgui`、`EUIPropertyImgui`、`EUILogImgui`；
3. 将 `ImGUIEditorLayout::drawDockSpace()` 逻辑迁入 `ImGUIMainWindow::Impl`；
4. 删除 `PluginUIImgui/Ext/ImGUIEditorLayout.h/.cpp`；
5. 修改 `EUIMainWindowImgui`，移除 `m_layout` 和 `ImGUIEditorLayout` include；
6. 在 `EPluginUIImgui::initThis()` 中挂载三个新 UI 对象；
7. 调整子节点顺序，确保 DockSpace 先创建、Menu 最后绘制；
8. 编译运行，确认三个面板仍停靠到原位置。

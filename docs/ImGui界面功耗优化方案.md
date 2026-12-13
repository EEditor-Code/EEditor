# ImGui UI 插件功耗优化方案

## 1. 问题现象

`PluginUIImgui` 界面程序在笔记本未接电源时，长时间运行会导致电池下降速度明显高于平时。

当前 UI 采用 Win32 + Vulkan + Dear ImGui，静态界面也会持续刷新。

## 2. 当前驱动链路

```text
EPluginUIImgui::initThis()
  m_timer.start(16);

ETimer(16ms)
  → EMainThreadPolling::update()
  → EUIVisitorTick::travelEItem(m_mainWindow)
  → EUIMainWindowImgui::tickBegin()
  → EUIMainWindowImgui::tick()
  → EUIMainWindowImgui::tickEnd()
       → ImGUIMainWindow::beginFrame()
       → ImGUIMainWindow::drawUI()
       → ImGUIMainWindow::endFrame()
            → ImGui::Render()
            → Vulkan Render / Present
```

同时 `ExeUI` 主循环每 10ms 唤醒一次：

```cpp
while (!polling->isExitRequested())
{
    polling->update();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
}
```

## 3. 功耗偏高的原因

1. ImGui 是 immediate-mode UI，没有“画面静止就停止重绘”的机制；
2. ETimer 每 16ms 触发一次，相当于持续约 60 FPS 绘制；
3. 每次 tick 都执行完整的 NewFrame / Render / Vulkan Present；
4. 高 DPI 下实际绘制分辨率为 2880×1620，像素量较大；
5. 窗口最小化或不可见时仍然持续渲染；
6. ExeUI 主循环每 10ms 无条件唤醒一次，即使没有任何任务。

因此，静态界面也会持续占用 CPU/GPU，导致笔记本电池消耗偏高。

## 4. 优化方向

### 4.1 快速验证：降低空闲刷新率

将：

```cpp
m_timer.start(16);
```

调整为：

```cpp
m_timer.start(33);   // 约 30 FPS
```

或临时调整为 50ms / 100ms，观察电池和 GPU 占用变化。

这是验证“持续刷新是否是主因”的最低成本方式，不应作为最终方案。

### 4.2 窗口不可见时暂停渲染

在 `EUIMainWindowImgui::tickBegin()` 或定时器回调中判断：

```cpp
if (IsIconic(hwnd) || !IsWindowVisible(hwnd))
{
    // 跳过本帧渲染
    return;
}
```

更彻底的方式：

- 窗口最小化时停止 ETimer；
- 窗口恢复时重新启动 ETimer。

### 4.3 脏标记 + 按需重绘（推荐）

给 `ImGUIMainWindow` 增加重绘状态：

```cpp
void requestRedraw();
bool needsRedraw() const;
```

重绘触发来源：

- 鼠标移动、按下、释放；
- 键盘输入；
- 鼠标滚轮；
- 窗口尺寸变化；
- DPI 变化；
- UI 数据发生变化；
- 动画或定时器状态发生变化。

只有 `needsRedraw()` 为 true 时才执行：

```text
beginFrame → drawUI → endFrame
```

静态界面没有变化时跳过完整渲染。

需要保留 Win32 消息处理，确保无渲染时仍能接收输入事件。

### 4.4 主循环改为事件等待

当前 `ExeUI` 每 10ms 轮询一次。建议给 `EMainThreadPolling` 增加唤醒事件：

- `post()` 投递任务时调用 `SetEvent`；
- `ExeUI` 主循环使用 `WaitForSingleObject` 或 `MsgWaitForMultipleObjects` 等待；
- 有任务、输入事件或退出请求时才唤醒。

这样静态界面时主线程可以真正阻塞，CPU/GPU 进入低功耗状态。

### 4.5 动画与静态 UI 分离

- 静态 UI：脏标记驱动，按需重绘；
- 动画 UI：临时提高刷新率；
- 动画结束后恢复空闲刷新。

不要让整个主窗口因为一个静态页面长期保持 60 FPS。

## 5. 推荐实施顺序

1. 将 ETimer 间隔从 16ms 调整为 33ms 或 50ms，做功耗对比；
2. 窗口最小化/不可见时暂停 timer 或跳过绘制；
3. 给 `ImGUIMainWindow` 增加脏标记与 `requestRedraw()`；
4. 输入事件和 UI 状态变化时置脏；
5. 主循环改为事件等待，减少 10ms 轮询唤醒；
6. 如有动画，再单独设计动画期间的临时高刷新率。

## 6. 验证方法

- 对比 16ms / 33ms / 100ms 刷新间隔下的电池下降速度；
- 观察任务管理器中 `ExeUI.exe` 的 CPU 和 GPU 占用；
- 检查窗口最小化后 GPU 占用是否下降；
- 检查无输入、无状态变化时是否停止 NewFrame / Present；
- 验证关闭窗口后进程仍能正常退出。

## 7. 结论

当前功耗偏高很可能主要来自持续 ImGui/Vulkan 重绘和主线程轮询唤醒。仅调整 ImGui 本身不够，需要从刷新策略、窗口可见性和主线程等待机制三个层面一起处理。

#include "ImGUIMainWindow.h"

#include <windows.h>
#include <imm.h> // GCS_RESULTSTR: WM_IME_COMPOSITION 判断用(仅常量, 不调 imm32 API)

#include <ECommonDefines.h>
#include <log/log.h>

#include <vsg/all.h>
#include <vsgImGui/RenderImGui.h>
#include <vsgImGui/SendEventsToImGui.h>
#include <vsgImGui/imgui.h>
#include <vsgImGui/imgui_internal.h> // DockBuilder: 内部 API, 仅在本文件使用

#include <VsgSceneUtil.h> // LibVsg: vsg 上下文单例(viewer/window/commandGraph/renderGraph/renderImGui)

#include "ImGUIFonts.h"
#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"

#include <algorithm>
#include <any>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace PluginUIImgui
{

namespace
{

constexpr int kClientWidth = 1280;
constexpr int kClientHeight = 720;

/**把 ImGui 期望的光标形状落到 Win32 系统光标。
 *  vsgImGui 只有渲染集成、没有平台光标实现；vsg 的 Win32 窗口类光标恒为箭头
 *  (Win32_Window.cpp 注册窗口类时 wc.hCursor=IDC_ARROW，WndProc 不处理 WM_SETCURSOR)。
 *  停靠分割线/文本输入/拖值行等 ImGui::SetMouseCursor 请求需要宿主每帧自己 SetCursor：
 *  beginFrame() 里先 DispatchMessage 处理 WM_SETCURSOR(DefWindowProc 会复位成类光标)，
 *  同帧的 recordAndSubmit → RenderImGui 回调末尾再覆盖回 ImGui 期望的形状。
 *  仅当系统光标位于客户区时才设置，避免盖掉非客户区(标题栏/边框)的系统光标。*/
void applyImGuiMouseCursor(HWND hwnd)
{
    if (hwnd == nullptr)
    {
        return;
    }

    const ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange)
    {
        return;
    }

    POINT cursorPos = {};
    RECT clientRect = {};
    if (!::GetCursorPos(&cursorPos)
        || !::ScreenToClient(hwnd, &cursorPos)
        || !::GetClientRect(hwnd, &clientRect)
        || cursorPos.x < clientRect.left || cursorPos.x >= clientRect.right
        || cursorPos.y < clientRect.top || cursorPos.y >= clientRect.bottom)
    {
        return;
    }

    const ImGuiMouseCursor cursor = ImGui::GetMouseCursor();
    if (cursor == ImGuiMouseCursor_None || io.MouseDrawCursor)
    {
        ::SetCursor(nullptr);
        return;
    }

    // 映射表与 imgui_impl_win32 的 ImGui_ImplWin32_UpdateMouseCursor 一致。
    LPCTSTR cursorId = IDC_ARROW;
    switch (cursor)
    {
    case ImGuiMouseCursor_Arrow:      cursorId = IDC_ARROW; break;
    case ImGuiMouseCursor_TextInput:  cursorId = IDC_IBEAM; break;
    case ImGuiMouseCursor_ResizeAll:  cursorId = IDC_SIZEALL; break;
    case ImGuiMouseCursor_ResizeEW:   cursorId = IDC_SIZEWE; break;
    case ImGuiMouseCursor_ResizeNS:   cursorId = IDC_SIZENS; break;
    case ImGuiMouseCursor_ResizeNESW: cursorId = IDC_SIZENESW; break;
    case ImGuiMouseCursor_ResizeNWSE: cursorId = IDC_SIZENWSE; break;
    case ImGuiMouseCursor_Hand:       cursorId = IDC_HAND; break;
    case ImGuiMouseCursor_Wait:       cursorId = IDC_WAIT; break;
    case ImGuiMouseCursor_Progress:   cursorId = IDC_APPSTARTING; break;
    case ImGuiMouseCursor_NotAllowed: cursorId = IDC_NO; break;
    default: break;
    }
    ::SetCursor(::LoadCursor(nullptr, cursorId));
}

/**钳制 vsgImGui 的 FrameEvent 处理器写入的 io.DeltaTime。
 *  vsgImGui 用高精度墙钟差计算 DeltaTime；按需渲染下空闲很久后的首帧间隔会很大,
 *  不钳制会导致 ImGui 时间/悬停计时/动画跳变。注册顺序须在 SendEventsToImGui 之后。*/
class DeltaTimeClampHandler : public vsg::Inherit<vsg::Visitor, DeltaTimeClampHandler>
{
public:
    static constexpr float kMaxDeltaTime = 0.25f;

    void apply(vsg::FrameEvent& frame) override
    {
        (void)frame;
        if (ImGui::GetCurrentContext() == nullptr)
        {
            return;
        }
        ImGuiIO& io = ImGui::GetIO();
        if (io.DeltaTime > kMaxDeltaTime)
        {
            io.DeltaTime = kMaxDeltaTime;
        }
        if (io.DeltaTime <= 0.0f)
        {
            io.DeltaTime = 0.001f;
        }
    }
};

/**IME / 文本输入桥（子类化 vsg 窗口 WndProc）。
 *  vsg 的 Win32 窗口只把 WM_KEYDOWN/UP 转成按键事件，完全不处理 WM_CHAR 与 WM_IME_*；
 *  vsgImGui(docking fork) 也去掉了从按键猜字符的注入。因此 InputText 拿不到文本输入，
 *  中文 IME 上屏结果更无从进入 ImGuiIO。这里照 imgui_impl_win32 的做法：
 *   - WM_CHAR            → AddInputCharacterUTF16(直接键入、IME 上屏文本都走这里)
 *   - WM_IME_COMPOSITION → 走默认过程并按 GCS_RESULTSTR 返回(与 imgui_impl_win32 相同)
 *   - WM_IME_CHAR        → 非 Unicode 窗口的 MBCS 兼容分支(Unicode 窗口交回默认过程转 WM_CHAR)
 *   - VK_PROCESSKEY 的键盘消息 → 吞掉不转给 vsg：IME 组合期间 Space/Enter/Backspace/方向键
 *     已被 IME 消费，若再生成 vsg 按键事件会同时触发 ImGui 的对应行为(提前提交/删字/挪光标)。
 *  其余消息原样转交 vsg 的 WndProc。*/

WNDPROC g_prevImGUIWndProc = nullptr;
UINT g_imeCodePage = CP_ACP;

void updateImeCodePage()
{
    // 与 imgui_impl_win32 一致：非 Unicode 窗口的 WM_CHAR/WM_IME_CHAR 按键盘布局码页转换。
    HKL layout = ::GetKeyboardLayout(0);
    LCID lcid = MAKELCID(HIWORD(layout), SORT_DEFAULT);
    DWORD codePage = CP_ACP;
    if (::GetLocaleInfoA(lcid, LOCALE_RETURN_NUMBER | LOCALE_IDEFAULTANSICODEPAGE,
                         reinterpret_cast<LPSTR>(&codePage), sizeof(codePage)) != 0)
    {
        g_imeCodePage = codePage;
    }
    else
    {
        g_imeCodePage = CP_ACP;
    }
}

LRESULT CALLBACK imeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CHAR:
        // WM_CHAR / WM_IME_CHAR / WM_IME_COMPOSITION 不总会生成 vsg 事件(IME 组合期
        // VK_PROCESSKEY 被吞)，需要主动请求重绘让按需调度出帧消费文本输入。
        VsgSceneUtil::instance().requestRedraw();
        if (ImGui::GetCurrentContext() != nullptr)
        {
            ImGuiIO& io = ImGui::GetIO();
            if (::IsWindowUnicode(hwnd))
            {
                if (wParam > 0 && wParam < 0x10000)
                {
                    io.AddInputCharacterUTF16(static_cast<ImWchar16>(wParam));
                }
            }
            else
            {
                wchar_t wch = 0;
                if (::MultiByteToWideChar(g_imeCodePage, MB_PRECOMPOSED,
                                          reinterpret_cast<const char*>(&wParam), 2, &wch, 1) > 0)
                {
                    io.AddInputCharacter(static_cast<unsigned int>(wch));
                }
            }
        }
        return 0;
    case WM_IME_CHAR:
        VsgSceneUtil::instance().requestRedraw();
        if (!::IsWindowUnicode(hwnd))
        {
            if (::IsDBCSLeadByte(HIBYTE(wParam)))
            {
                wParam = static_cast<WPARAM>(MAKEWORD(HIBYTE(wParam), LOBYTE(wParam)));
            }
            wchar_t wch = 0;
            if (::MultiByteToWideChar(g_imeCodePage, MB_PRECOMPOSED,
                                      reinterpret_cast<const char*>(&wParam), 2, &wch, 1) > 0
                && ImGui::GetCurrentContext() != nullptr)
            {
                ImGui::GetIO().AddInputCharacterUTF16(static_cast<ImWchar16>(wch));
            }
            return 1;
        }
        break; // Unicode 窗口：交给 DefWindowProc/TranslateMessage 转成 WM_CHAR
    case WM_IME_COMPOSITION:
    {
        VsgSceneUtil::instance().requestRedraw();
        LRESULT result = ::DefWindowProcW(hwnd, msg, wParam, lParam);
        return (lParam & GCS_RESULTSTR) ? 1 : result;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (wParam == VK_PROCESSKEY)
        {
            return 0; // IME 组合期间的按键已被 IME 消费，不生成 vsg 按键事件
        }
        break;
    case WM_INPUTLANGCHANGE:
        updateImeCodePage();
        break;
    default:
        break;
    }

    if (g_prevImGUIWndProc != nullptr)
    {
        return ::CallWindowProcW(g_prevImGUIWndProc, hwnd, msg, wParam, lParam);
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

void installImeBridge(HWND hwnd)
{
    if (hwnd == nullptr || g_prevImGUIWndProc != nullptr)
    {
        return;
    }
    updateImeCodePage();
    g_prevImGUIWndProc = reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC));
    ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&imeWndProc));
}

void uninstallImeBridge(HWND hwnd)
{
    if (hwnd == nullptr || g_prevImGUIWndProc == nullptr)
    {
        return;
    }
    ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_prevImGUIWndProc));
    g_prevImGUIWndProc = nullptr;
}

} // namespace

struct ImGUIMainWindow::Impl
{
    // vsg 对象(viewer/window/commandGraph/renderGraph/renderImGui)不保存在本类,
    // 统一交给 LibVsg 的 VsgSceneUtil 单例持有(见 initialize/shutdown 的 setContext/clearContext)。
    HWND hwnd = nullptr; // vsg 窗口的原生句柄(用于光标判断与 IME 桥)
    std::function<void()> drawUiCallback;
    float dpiScale = 1.0f;

    bool initialized = false;

    // ---- 按需渲染调度状态(仅主线程访问) ----
    bool hadEventsThisTick = false;       ///< 本轮空闲泵是否收到窗口事件(含已分发)
    bool redrawConsumedThisTick = false;  ///< 本轮是否消费了外部重绘请求/日志变化
    int settleFrames = 0;                 ///< 还需补渲染的收敛帧数(输入/请求后立即模式状态收敛)
    std::vector<std::chrono::steady_clock::time_point> hoverWakeups; ///< 悬停延迟 tooltip 的一次性唤醒点(有序)
    std::chrono::steady_clock::time_point periodicWakeup =
        std::chrono::steady_clock::time_point::max(); ///< 光标闪烁/imgui.ini 自动保存的周期唤醒点
    uint64_t lastLogGeneration = 0;
    size_t lastLogCount = 0;
    uint64_t renderedFrames = 0;
    uint64_t idlePolls = 0;

    bool hasCentre = false;
    bool resetLayoutPending = false;
    std::vector<std::string> centreWindowNames;
    std::vector<std::string> pendingCentreWindows;
    std::vector<std::string> currentCentreWindows;

    void setCentreWindows(const std::vector<std::string>& windowNames);
    void resetLayout();
    bool initialize();
    void buildDefaultDockLayout(ImGuiID dockId, const ImVec2& size);
    void drawDockSpace();
    bool pumpEvents();
    bool needsFrame();
    bool checkLogChanged();
    bool beginFrame();
    void afterFrame();
    void shutdown();
};

void ImGUIMainWindow::Impl::buildDefaultDockLayout(
    ImGuiID dockId, const ImVec2& size)
{
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, size);

    ImGuiID center = dockId;
    const ImGuiID left = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Left, 0.22f, nullptr, &center);
    const ImGuiID right = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Right, 0.28f, nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Down, 0.25f, nullptr, &center);

    ImGui::DockBuilderDockWindow("Tree", left);
    ImGui::DockBuilderDockWindow("Property", right);
    ImGui::DockBuilderDockWindow("Log", bottom);
    // 每个 centre 窗口都停靠到同一中心节点，形成可切换的文档 tab。
    for (const std::string& name : currentCentreWindows)
    {
        ImGui::DockBuilderDockWindow(name.c_str(), center);
    }
    ImGui::DockBuilderFinish(dockId);
}

void ImGUIMainWindow::Impl::setCentreWindows(
    const std::vector<std::string>& windowNames)
{
    hasCentre = !windowNames.empty();
    currentCentreWindows = windowNames;
    for (const std::string& name : windowNames)
    {
        if (std::find(centreWindowNames.begin(), centreWindowNames.end(), name)
            == centreWindowNames.end())
        {
            centreWindowNames.push_back(name);
            pendingCentreWindows.push_back(name);
        }
    }
}

void ImGUIMainWindow::Impl::resetLayout()
{
    resetLayoutPending = true;
}

void ImGUIMainWindow::Impl::drawDockSpace()
{
    // 步骤 1：读取菜单栏与工具栏的实际高度，计算 Dock 主区域的位置和尺寸。
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    float menuHeight = ImGUIMenu::menuBarHeight();
    if (menuHeight <= 0.0f)
    {
        menuHeight = ImGUITheme::dp(26.0f);
    }
    float toolbarHeight = ImGUIToolBar::toolbarHeight();
    if (toolbarHeight <= 0.0f)
    {
        toolbarHeight = ImGUITheme::dp(32.0f);
    }

    // 步骤 2：将 Dock 宿主窗口放置在工具栏正下方，占满剩余区域。
    ImGui::SetNextWindowPos(ImVec2(
        viewport->Pos.x,
        viewport->Pos.y + menuHeight + toolbarHeight));
    ImGui::SetNextWindowSize(ImVec2(
        ImMax(viewport->Size.x, 1.0f),
        ImMax(viewport->Size.y - menuHeight - toolbarHeight, 1.0f)));
    ImGui::SetNextWindowViewport(viewport->ID);

    // 步骤 3：创建无标题栏、无背景、不可移动的 Dock 宿主窗口。
    const ImGuiWindowFlags hostFlags =
        ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoDocking
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoNavFocus
        | ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##EEditorDockHost", nullptr, hostFlags);
    ImGui::PopStyleVar(3);

    // 步骤 4：首次运行时构建默认三面板停靠布局，并提交 DockSpace。
    const ImGuiID dockId = ImGui::GetID("EEditorDockSpace");
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (resetLayoutPending)
    {
        resetLayoutPending = false;
        if (avail.x > 1.0f && avail.y > 1.0f)
        {
            // 重置布局：按当前窗口重建默认停靠布局(须在 DockSpace 提交前运行)。
            buildDefaultDockLayout(dockId, avail);
            pendingCentreWindows.clear();
        }
    }
    const bool hasSavedLayout = ImGui::DockBuilderGetNode(dockId) != nullptr;
    if (!hasSavedLayout && avail.x > 1.0f && avail.y > 1.0f)
    {
        // DockBuilder 必须在节点提交(DockSpace)之前运行。
        buildDefaultDockLayout(dockId, avail);
        pendingCentreWindows.clear();
    }
    else if (!pendingCentreWindows.empty())
    {
        // 已有保存布局或运行中新增 centre：补停靠到中心节点形成 tab。
        ImGuiDockNode* centralNode = ImGui::DockBuilderGetCentralNode(dockId);
        if (centralNode != nullptr)
        {
            for (const std::string& name : pendingCentreWindows)
            {
                ImGui::DockBuilderDockWindow(name.c_str(), centralNode->ID);
            }
            ImGui::DockBuilderFinish(dockId);
        }
        pendingCentreWindows.clear();
    }
    const ImGuiDockNodeFlags dockFlags = hasCentre
        ? ImGuiDockNodeFlags_None
        : ImGuiDockNodeFlags_PassthruCentralNode;
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), dockFlags);
    ImGui::End();
}

bool ImGUIMainWindow::Impl::initialize()
{
    if (initialized)
    {
        return true;
    }

    // 系统 DPI 缩放(与旧 Win32 后端保持同样的尺寸口径)。
    SetProcessDPIAware();
    const UINT systemDpi = GetDpiForSystem();
    dpiScale = systemDpi > 0 ? static_cast<float>(systemDpi) / 96.0f : 1.0f;
    if (dpiScale < 1.0f)
    {
        dpiScale = 1.0f;
    }

    VsgSceneUtil::installELogLogger();

    auto traits = vsg::WindowTraits::create();
    traits->windowTitle = "PluginUIImgui - Dear ImGui Docking (VSG)";
    traits->width = static_cast<uint32_t>(kClientWidth * dpiScale);
    traits->height = static_cast<uint32_t>(kClientHeight * dpiScale);
    traits->debugLayer = false;
    traits->debugUtils = false;

    // vsg 对象建好后交给 LibVsg 的 VsgSceneUtil 单例统一持有(本类不再保存 vsg 成员)。
    auto viewer = vsg::Viewer::create();
    auto window = vsg::Window::create(traits);
    if (!window)
    {
        ELOG_ERROR("ImGUIMainWindow: failed to create vsg window");
        return false;
    }
    viewer->addWindow(window);
    // vsg 的 Win32 窗口创建后会把 HWND 写回 traits->nativeWindow(见 Win32_Window.cpp)。
    if (HWND* nativeHwnd = std::any_cast<HWND>(&traits->nativeWindow))
    {
        hwnd = *nativeHwnd;
    }

    // 本插件只有 ImGui 叠加层，没有 3D 场景：RenderGraph 直接挂 RenderImGui。
    auto commandGraph = vsg::CommandGraph::create(window);
    auto renderGraph = vsg::RenderGraph::create(window);
    commandGraph->addChild(renderGraph);

    // ImGui 上下文须在 vsgImGui::RenderImGui 创建前准备好：
    //  RenderImGui 初始化时若尚无上下文会自行 CreateContext，且会按 renderpass 是否
    //  为 sRGB 一次性把「当时」的样式色转线性 —— 所以 IO flags、主题、字体都要先设；
    //  上下文的销毁由 RenderImGui 析构负责(见 shutdown)。
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // 宿主自己实现光标形状(见 applyImGuiMouseCursor)。
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;

    // 主视口绑定 HWND：imgui 核心内置的 Win32 默认 Platform_SetImeDataFn 用它把
    // IME 组合窗/候选窗定位到 InputText 光标处(imgui.cpp Platform_SetImeDataFn_DefaultImpl)。
    if (ImGuiViewport* mainViewport = ImGui::GetMainViewport())
    {
        mainViewport->PlatformHandleRaw = hwnd;
        mainViewport->PlatformHandle = hwnd;
    }
    // 子类化 vsg 窗口 WndProc，接管 WM_CHAR / WM_IME_* 文本输入。
    installImeBridge(hwnd);

    // vsg 渲染目标为 sRGB: vsgImGui::RenderImGui 创建时会把 style.Colors 做一次 sRGB→线性转换,
    // 令 tokens() 同样输出线性色, 手动 PushStyleColor/drawlist 的用色才与 style 同空间(见 ImGUITheme.h)。
    ImGUITheme::setLinearColorSpace(true);
    ImGUITheme::apply(dpiScale);
    if (!ImGUIFonts::load())
    {
        ELOG_WARN("ImGUIFonts: fallback to ImGui default font");
    }

    auto renderImGui = vsgImGui::RenderImGui::create(window);
    if (!renderImGui)
    {
        ELOG_ERROR("ImGUIMainWindow: failed to create vsgImGui::RenderImGui");
        uninstallImeBridge(hwnd);
        hwnd = nullptr;
        ImGui::DestroyContext();
        return false; // 局部 ref_ptr 析构: renderGraph/commandGraph/viewer/window
    }
    renderImGui->add(vsgImGui::RenderImGui::LegacyFunction(
        [this]() -> bool
        {
            // vsgImGui 已在此回调前执行 ImGui::NewFrame：
            // 先创建 DockSpace，再驱动各 EUI 面板绘制。
            drawDockSpace();
            if (drawUiCallback)
            {
                drawUiCallback();
            }
            // 必须在所有面板提交完之后取期望光标(属性面板拖值行的 SetMouseCursor 发生在
            // drawUiCallback 的 tick 里)。
            applyImGuiMouseCursor(hwnd);
            return true;
        }));
    renderGraph->addChild(renderImGui);

    // 事件处理器顺序：SendEventsToImGui 先消费输入(ImGui 需要的按键会标记 handled)；
    // CloseHandler 只响应窗口关闭/终止事件 —— 它的默认 closeKey 是 Esc，必须禁用，
    // 否则在面板弹层里按 Esc 会把整个主窗口关掉。
    viewer->addEventHandler(vsgImGui::SendEventsToImGui::create());
    // 排在 SendEventsToImGui 之后, 钳制其按墙钟差写入的 io.DeltaTime。
    viewer->addEventHandler(DeltaTimeClampHandler::create());
    auto closeHandler = vsg::CloseHandler::create(viewer);
    closeHandler->closeKey = vsg::KEY_Undefined;
    viewer->addEventHandler(closeHandler);

    viewer->assignRecordAndSubmitTaskAndPresentation({commandGraph});
    viewer->compile();

    // 全部 vsg 对象移交 LibVsg 单例统一持有(未来 Plugin3DVsg 等插件经 VsgSceneUtil 取用)。
    VsgSceneUtil::instance().setContext(viewer, window, commandGraph, renderGraph, renderImGui);

    lastLogGeneration = ELog::instance()->getGeneration();
    lastLogCount = ELog::instance()->getLogCount();
    settleFrames = 2; // 首帧后补两帧, 让停靠布局/日志滚动等初始状态收敛
    initialized = true;
    ELOG_INFO("ImGUIMainWindow DPI scale=%.2f, vsg window=%ux%u",
              dpiScale, window->extent2D().width, window->extent2D().height);
    return true;
}

bool ImGUIMainWindow::Impl::pumpEvents()
{
    hadEventsThisTick = false;
    redrawConsumedThisTick = false;
    if (!initialized)
    {
        return true;
    }

    VsgSceneUtil& vsgContext = VsgSceneUtil::instance();
    vsg::ref_ptr<vsg::Viewer> viewer = vsgContext.viewer();
    vsg::ref_ptr<vsg::Window> window = vsgContext.window();
    if (!viewer || !window)
    {
        return false;
    }

    // 只轮询窗口事件(非阻塞 PeekMessage + 分发)并入 ImGui 队列, 不进入 Vulkan。
    // 之后若需渲染, advanceToNextFrame 会再次 pollEvents(true) 清空事件表,
    // 因此这里必须先 handleEvents 分发, 否则事件会被丢弃。
    hadEventsThisTick = viewer->pollEvents(true);
    if (hadEventsThisTick)
    {
        viewer->handleEvents();
    }

    // CloseHandler 可能在 handleEvents 中关闭 viewer(窗口关闭/终止事件)。
    if (!viewer->active() || !window->valid())
    {
        return false;
    }
    return true;
}

bool ImGUIMainWindow::Impl::checkLogChanged()
{
    ELog* log = ELog::instance();
    if (log == nullptr)
    {
        return false;
    }
    const uint64_t generation = log->getGeneration();
    const size_t count = log->getLogCount();
    if (generation == lastLogGeneration && count == lastLogCount)
    {
        return false;
    }
    lastLogGeneration = generation;
    lastLogCount = count;
    return true;
}

bool ImGUIMainWindow::Impl::needsFrame()
{
    if (!initialized)
    {
        return true;
    }

    VsgSceneUtil& vsgContext = VsgSceneUtil::instance();
    vsg::ref_ptr<vsg::Window> window = vsgContext.window();
    if (!window)
    {
        return false;
    }
    // 最小化/隐藏时不出帧; 恢复时的 Expose/Configure 事件会重新唤醒渲染。
    // 外部请求/脏标记不消费, 保持挂起直到窗口可见。
    if (!window->visible())
    {
        return false;
    }

    bool need = hadEventsThisTick;
    if (vsgContext.consumeRedrawRequest())
    {
        redrawConsumedThisTick = true;
        need = true;
    }
    if (vsgContext.continuousRendering())
    {
        need = true;
    }
    if (checkLogChanged())
    {
        // 任意线程写日志(ELog::addLog)都通过代际/条数变化触发重绘。
        redrawConsumedThisTick = true;
        need = true;
    }
    if (settleFrames > 0)
    {
        need = true;
    }

    const auto now = std::chrono::steady_clock::now();
    while (!hoverWakeups.empty() && hoverWakeups.front() <= now)
    {
        hoverWakeups.erase(hoverWakeups.begin());
        need = true;
    }
    if (periodicWakeup <= now)
    {
        periodicWakeup = std::chrono::steady_clock::time_point::max();
        need = true;
    }

    if (ImGuiContext* g = ImGui::GetCurrentContext())
    {
        ImGuiIO& io = ImGui::GetIO();
        // 按住鼠标(拖值/滚动条/± 长按重复/停靠拖拽)期间连续出帧, 松开后回到按需。
        if (io.MouseDown[0] || io.MouseDown[1] || io.MouseDown[2])
        {
            need = true;
        }
        // 非文本输入类的活跃项(按键重复等); 文本输入由光标闪烁周期唤醒负责。
        if (ImGui::IsAnyItemActive() && !io.WantTextInput)
        {
            need = true;
        }
        // Ctrl+Tab 窗口切换的淡入淡出等内部动画。
        if (g->NavWindowingTargetAnim != nullptr)
        {
            need = true;
        }
        // 输入事件 trickle 队列(ConfigInputTrickleEventQueue)跨帧残留时需补帧消化。
        if (g->InputEventsQueue.Size > 0)
        {
            need = true;
        }
    }
    return need;
}

void ImGUIMainWindow::Impl::afterFrame()
{
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();

    const bool inputOrRequest = hadEventsThisTick || redrawConsumedThisTick;
    if (inputOrRequest && settleFrames < 1)
    {
        // 输入/请求触发的帧之后再补一帧, 让 OpenPopup/BeginPopup/菜单/停靠等立即模式状态收敛。
        settleFrames = 1;
    }

    if (ImGuiContext* g = ImGui::GetCurrentContext())
    {
        ImGuiIO& io = ImGui::GetIO();
        const ImGuiStyle& style = ImGui::GetStyle();
        auto at = [now](float seconds) {
            return now + std::chrono::duration_cast<Clock::duration>(
                             std::chrono::duration<double>(std::max(seconds, 0.0f)));
        };

        if (hadEventsThisTick)
        {
            // 鼠标/按键事件帧: 若鼠标停在窗口内且未按键, 安排若干一次性唤醒帧
            // 满足 ImGui 悬停延迟 tooltip(Stationary 解锁在下一帧 NewFrame 开头使用
            // 上一帧累计的 MouseStationaryTimer, 因此至少需要两次唤醒)。
            hoverWakeups.clear();
            const bool mouseDown =
                io.MouseDown[0] || io.MouseDown[1] || io.MouseDown[2];
            const bool mouseInside =
                ImGui::IsMousePosValid(&io.MousePos)
                && io.MousePos.x >= 0.0f && io.MousePos.y >= 0.0f
                && io.MousePos.x < io.DisplaySize.x
                && io.MousePos.y < io.DisplaySize.y;
            if (!mouseDown && mouseInside && g->HoveredWindow != nullptr)
            {
                const float stationary = std::max(style.HoverStationaryDelay, 0.0f);
                const float shortDelay = std::max(style.HoverDelayShort, 0.0f);
                const float normalDelay = std::max(style.HoverDelayNormal, 0.0f);
                hoverWakeups.push_back(at(stationary + 0.02f));
                hoverWakeups.push_back(at(stationary + shortDelay + 0.02f));
                hoverWakeups.push_back(
                    at(stationary + shortDelay + normalDelay + 0.02f));
            }
        }

        // 周期性唤醒: InputText 光标闪烁(0.8s 显/0.4s 隐) 与 imgui.ini 自动保存
        // (SettingsDirtyTimer 在 NewFrame 里按 DeltaTime 递减, 需定期出帧让它到期落盘)。
        periodicWakeup = Clock::time_point::max();
        auto wake = [&](double seconds) {
            const auto t = now + std::chrono::duration_cast<Clock::duration>(
                                     std::chrono::duration<double>(seconds));
            if (t < periodicWakeup)
            {
                periodicWakeup = t;
            }
        };
        if (io.ConfigInputTextCursorBlink && io.WantTextInput)
        {
            wake(0.25);
        }
        if (g->SettingsDirtyTimer > 0.0f)
        {
            const bool busy = inputOrRequest
                || io.MouseDown[0] || io.MouseDown[1] || io.MouseDown[2]
                || ImGui::IsAnyItemActive()
                || VsgSceneUtil::instance().continuousRendering();
            if (!busy)
            {
                // 已空闲: 直接落盘并清掉 5s 防抖计时器, 避免为等自动保存反复唤醒出帧。
                if (io.IniFilename != nullptr)
                {
                    ImGui::SaveIniSettingsToDisk(io.IniFilename);
                }
                g->SettingsDirtyTimer = 0.0f;
            }
            else
            {
                // 交互中: 由后续输入/连续帧推进, 停手后的空闲帧会落盘。
                wake(0.25);
            }
        }
    }
    else
    {
        hoverWakeups.clear();
        periodicWakeup = Clock::time_point::max();
    }

    hadEventsThisTick = false;
    redrawConsumedThisTick = false;
}

bool ImGUIMainWindow::Impl::beginFrame()
{
    vsg::ref_ptr<vsg::Viewer> viewer = VsgSceneUtil::instance().viewer();
    if (!initialized || !viewer)
    {
        return false;
    }

    if (settleFrames > 0)
    {
        --settleFrames;
    }

    if (!viewer->advanceToNextFrame())
    {
        return false;
    }

    // vsg::Viewer 默认不启用多线程任务(_threading=false)：下面三步都在调用线程
    // (主线程)同步执行，RenderImGui 的 UI 回调里对 ENode / 模型的访问因此仍是主线程。
    viewer->handleEvents();
    viewer->update();
    viewer->recordAndSubmit(); // 内部由 RenderImGui 执行 NewFrame/回调/EndFrame/Render
    viewer->present();
    ++renderedFrames;
    return true;
}

void ImGUIMainWindow::Impl::shutdown()
{
    VsgSceneUtil& vsgContext = VsgSceneUtil::instance();
    if (!initialized && !vsgContext.viewer() && !vsgContext.window())
    {
        return;
    }

    // 先把 WndProc 还原给 vsg，再销毁窗口（避免销毁期间的窗口消息进到我们的桥）。
    uninstallImeBridge(hwnd);

    // 按需渲染下 imgui.ini 的自动保存(5s 防抖)可能尚未到期, 退出前兜底落盘。
    if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().IniFilename != nullptr)
    {
        ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
    }

    ELOG_INFO("ImGUIMainWindow: frames rendered=%llu, idle polls=%llu",
              static_cast<unsigned long long>(renderedFrames),
              static_cast<unsigned long long>(idlePolls));
    hoverWakeups.clear();
    periodicWakeup = std::chrono::steady_clock::time_point::max();
    settleFrames = 0;
    hadEventsThisTick = false;
    redrawConsumedThisTick = false;
    renderedFrames = 0;
    idlePolls = 0;

    if (vsg::ref_ptr<vsg::Viewer> viewer = vsgContext.viewer())
    {
        viewer->deviceWaitIdle();
    }

    // 先摘掉 RenderGraph 对 RenderImGui 的引用: RenderImGui 析构负责 ImGui_ImplVulkan_Shutdown
    // + 销毁 ImPlot/ImGui 上下文, 必须发生在 device/window 销毁之前(clearContext 内部顺序保证)。
    if (vsg::ref_ptr<vsg::RenderGraph> renderGraph = vsgContext.renderGraph())
    {
        renderGraph->children.clear();
    }
    vsgContext.clearContext();
    hwnd = nullptr;

    initialized = false;
}

ImGUIMainWindow::ImGUIMainWindow()
    : m_impl(std::make_unique<Impl>())
{
}

ImGUIMainWindow::~ImGUIMainWindow() = default;

bool ImGUIMainWindow::initialize()
{
    return m_impl->initialize();
}

void ImGUIMainWindow::setDrawCallback(std::function<void()> callback)
{
    m_impl->drawUiCallback = std::move(callback);
}

void ImGUIMainWindow::setCentreWindows(
    const std::vector<std::string>& windowNames)
{
    m_impl->setCentreWindows(windowNames);
}

void ImGUIMainWindow::resetLayout()
{
    m_impl->resetLayout();
}

bool ImGUIMainWindow::beginFrame()
{
    return m_impl->beginFrame();
}

void ImGUIMainWindow::endFrame()
{
    // 帧提交已由 beginFrame() 内的 vsg 渲染循环完成。
}

void ImGUIMainWindow::requestRedraw()
{
    VsgSceneUtil::instance().requestRedraw();
}

bool ImGUIMainWindow::pumpEvents()
{
    return m_impl->pumpEvents();
}

bool ImGUIMainWindow::needsFrame()
{
    const bool need = m_impl->needsFrame();
    if (!need && m_impl->initialized)
    {
        ++m_impl->idlePolls;
    }
    return need;
}

void ImGUIMainWindow::afterFrame()
{
    m_impl->afterFrame();
}

void ImGUIMainWindow::shutdown()
{
    m_impl->shutdown();
}

} // namespace PluginUIImgui

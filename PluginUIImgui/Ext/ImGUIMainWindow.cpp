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

#include "ImGUIFonts.h"
#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"

#include <algorithm>
#include <any>
#include <string>
#include <vector>

namespace PluginUIImgui
{

namespace
{

constexpr int kClientWidth = 1280;
constexpr int kClientHeight = 720;

/**vsg 日志重定向到应用 ELOG。*/
class ImGUIVsgLogger : public vsg::Inherit<vsg::Logger, ImGUIVsgLogger>
{
public:
    ImGUIVsgLogger() = default;

    void flush() override {}

protected:
    void debug_implementation(const std::string_view& message) override
    {
        ELOG_DEBUG("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void info_implementation(const std::string_view& message) override
    {
        ELOG_INFO("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void warn_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG(WARN): %.*s", static_cast<int>(message.size()), message.data());
    }
    void error_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void fatal_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG(FATAL): %.*s", static_cast<int>(message.size()), message.data());
    }
};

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
    vsg::ref_ptr<vsg::Viewer> viewer;
    vsg::ref_ptr<vsg::Window> window;
    vsg::ref_ptr<vsg::CommandGraph> commandGraph;
    vsg::ref_ptr<vsg::RenderGraph> renderGraph;
    vsg::ref_ptr<vsgImGui::RenderImGui> renderImGui;

    HWND hwnd = nullptr; // vsg 窗口的原生句柄(用于判断光标是否在客户区)
    std::function<void()> drawUiCallback;
    float dpiScale = 1.0f;

    bool initialized = false;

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
    bool beginFrame();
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

    vsg::Logger::instance() = ImGUIVsgLogger::create();

    auto traits = vsg::WindowTraits::create();
    traits->windowTitle = "PluginUIImgui - Dear ImGui Docking (VSG)";
    traits->width = static_cast<uint32_t>(kClientWidth * dpiScale);
    traits->height = static_cast<uint32_t>(kClientHeight * dpiScale);
    traits->debugLayer = false;
    traits->debugUtils = false;

    viewer = vsg::Viewer::create();
    window = vsg::Window::create(traits);
    if (!window)
    {
        ELOG_ERROR("ImGUIMainWindow: failed to create vsg window");
        viewer.reset();
        return false;
    }
    viewer->addWindow(window);
    // vsg 的 Win32 窗口创建后会把 HWND 写回 traits->nativeWindow(见 Win32_Window.cpp)。
    if (HWND* nativeHwnd = std::any_cast<HWND>(&traits->nativeWindow))
    {
        hwnd = *nativeHwnd;
    }

    // 本插件只有 ImGui 叠加层，没有 3D 场景：RenderGraph 直接挂 RenderImGui。
    commandGraph = vsg::CommandGraph::create(window);
    renderGraph = vsg::RenderGraph::create(window);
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

    ImGUITheme::apply(dpiScale);
    if (!ImGUIFonts::load())
    {
        ELOG_WARN("ImGUIFonts: fallback to ImGui default font");
    }

    renderImGui = vsgImGui::RenderImGui::create(window);
    if (!renderImGui)
    {
        ELOG_ERROR("ImGUIMainWindow: failed to create vsgImGui::RenderImGui");
        ImGui::DestroyContext();
        renderGraph.reset();
        commandGraph.reset();
        viewer.reset();
        window.reset();
        return false;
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
    auto closeHandler = vsg::CloseHandler::create(viewer);
    closeHandler->closeKey = vsg::KEY_Undefined;
    viewer->addEventHandler(closeHandler);

    viewer->assignRecordAndSubmitTaskAndPresentation({commandGraph});
    viewer->compile();

    initialized = true;
    ELOG_INFO("ImGUIMainWindow DPI scale=%.2f, vsg window=%ux%u",
              dpiScale, window->extent2D().width, window->extent2D().height);
    return true;
}

bool ImGUIMainWindow::Impl::beginFrame()
{
    if (!initialized || !viewer)
    {
        return false;
    }

    if (!viewer->advanceToNextFrame())
    {
        return false;
    }

    // vsg::Viewer 默认不启用多线程任务(_threading=false)：下面三步都在调用线程
    // (主线程)同步执行，RenderImGui 的 UI 回调里对 EItem / 模型的访问因此仍是主线程。
    viewer->handleEvents();
    viewer->update();
    viewer->recordAndSubmit(); // 内部由 RenderImGui 执行 NewFrame/回调/EndFrame/Render
    viewer->present();
    return true;
}

void ImGUIMainWindow::Impl::shutdown()
{
    if (!initialized && !viewer && !window)
    {
        return;
    }

    // 先把 WndProc 还原给 vsg，再销毁窗口（避免销毁期间的窗口消息进到我们的桥）。
    uninstallImeBridge(hwnd);

    if (viewer)
    {
        viewer->deviceWaitIdle();
    }

    // 先释放 RenderImGui(其析构负责 ImGui_ImplVulkan_Shutdown + 销毁 ImPlot/ImGui
    // 上下文)，且必须发生在 device/window 销毁之前。
    if (renderGraph)
    {
        renderGraph->children.clear();
    }
    renderImGui.reset();
    renderGraph.reset();
    commandGraph.reset();
    viewer.reset();
    window.reset();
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

void ImGUIMainWindow::shutdown()
{
    m_impl->shutdown();
}

} // namespace PluginUIImgui

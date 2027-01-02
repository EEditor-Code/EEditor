// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

// ImGUIMainWindow 的 Emscripten(WebAssembly + WebGL2) 实现。
// 与 Windows(vsg + vsgImGui) 实现提供完全相同的接口：
//   initialize() → beginFrame() → endFrame() → shutdown()
// 渲染使用 Dear ImGui 的 OpenGL3 后端（GLES3 / WebGL2）；
// 平台输入（鼠标/滚轮/键盘/文本）通过 Emscripten HTML5 回调送入 ImGuiIO。

#include "ImGUIMainWindow.h"

#ifdef __EMSCRIPTEN__

#include <ECommonDefines.h>

#include <emscripten.h>
#include <emscripten/html5.h>

#include "imgui.h"
#include "imgui_internal.h" // DockBuilder: 内部 API, 仅在本文件使用
#include "imgui_impl_opengl3.h"

#include "ImGUIFonts.h"
#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"

#include <algorithm>
#include <cfloat>
#include <cstring>

namespace PluginUIImgui
{

namespace
{

constexpr const char* kCanvasSelector = "#canvas";
constexpr float kFallbackWidth = 1280.0f;
constexpr float kFallbackHeight = 720.0f;

/**DOM KeyboardEvent.code → ImGuiKey。 */
ImGuiKey browserCodeToImGuiKey(const char* code)
{
    if (code == nullptr || code[0] == '\0')
    {
        return ImGuiKey_None;
    }

    if (std::strncmp(code, "Key", 3) == 0
        && code[3] >= 'A' && code[3] <= 'Z' && code[4] == '\0')
    {
        return static_cast<ImGuiKey>(ImGuiKey_A + (code[3] - 'A'));
    }
    if (std::strncmp(code, "Digit", 5) == 0
        && code[5] >= '0' && code[5] <= '9' && code[6] == '\0')
    {
        return static_cast<ImGuiKey>(ImGuiKey_0 + (code[5] - '0'));
    }
    if (std::strncmp(code, "Numpad", 6) == 0
        && code[6] >= '0' && code[6] <= '9' && code[7] == '\0')
    {
        return static_cast<ImGuiKey>(ImGuiKey_Keypad0 + (code[6] - '0'));
    }
    if (code[0] == 'F')
    {
        int number = 0;
        const char* p = code + 1;
        while (*p >= '0' && *p <= '9')
        {
            number = number * 10 + (*p - '0');
            ++p;
        }
        // F5 / F12 留给浏览器（刷新 / 开发者工具）
        if (*p == '\0' && number >= 1 && number <= 24
            && number != 5 && number != 12)
        {
            return static_cast<ImGuiKey>(ImGuiKey_F1 + (number - 1));
        }
        return ImGuiKey_None;
    }

    static const struct
    {
        const char* code;
        ImGuiKey key;
    } kMap[] = {
        {"Tab", ImGuiKey_Tab},
        {"ArrowLeft", ImGuiKey_LeftArrow},
        {"ArrowRight", ImGuiKey_RightArrow},
        {"ArrowUp", ImGuiKey_UpArrow},
        {"ArrowDown", ImGuiKey_DownArrow},
        {"PageUp", ImGuiKey_PageUp},
        {"PageDown", ImGuiKey_PageDown},
        {"Home", ImGuiKey_Home},
        {"End", ImGuiKey_End},
        {"Insert", ImGuiKey_Insert},
        {"Delete", ImGuiKey_Delete},
        {"Backspace", ImGuiKey_Backspace},
        {"Space", ImGuiKey_Space},
        {"Enter", ImGuiKey_Enter},
        {"NumpadEnter", ImGuiKey_KeypadEnter},
        {"Escape", ImGuiKey_Escape},
        {"ControlLeft", ImGuiKey_LeftCtrl},
        {"ControlRight", ImGuiKey_RightCtrl},
        {"ShiftLeft", ImGuiKey_LeftShift},
        {"ShiftRight", ImGuiKey_RightShift},
        {"AltLeft", ImGuiKey_LeftAlt},
        {"AltRight", ImGuiKey_RightAlt},
        {"MetaLeft", ImGuiKey_LeftSuper},
        {"MetaRight", ImGuiKey_RightSuper},
        {"CapsLock", ImGuiKey_CapsLock},
        {"ScrollLock", ImGuiKey_ScrollLock},
        {"NumLock", ImGuiKey_NumLock},
        {"PrintScreen", ImGuiKey_PrintScreen},
        {"Pause", ImGuiKey_Pause},
        {"Minus", ImGuiKey_Minus},
        {"Equal", ImGuiKey_Equal},
        {"BracketLeft", ImGuiKey_LeftBracket},
        {"BracketRight", ImGuiKey_RightBracket},
        {"Backslash", ImGuiKey_Backslash},
        {"Semicolon", ImGuiKey_Semicolon},
        {"Quote", ImGuiKey_Apostrophe},
        {"Backquote", ImGuiKey_GraveAccent},
        {"Comma", ImGuiKey_Comma},
        {"Period", ImGuiKey_Period},
        {"Slash", ImGuiKey_Slash},
        {"NumpadDecimal", ImGuiKey_KeypadDecimal},
        {"NumpadDivide", ImGuiKey_KeypadDivide},
        {"NumpadMultiply", ImGuiKey_KeypadMultiply},
        {"NumpadSubtract", ImGuiKey_KeypadSubtract},
        {"NumpadAdd", ImGuiKey_KeypadAdd},
        {"NumpadEqual", ImGuiKey_KeypadEqual},
    };

    for (const auto& entry : kMap)
    {
        if (std::strcmp(code, entry.code) == 0)
        {
            return entry.key;
        }
    }
    return ImGuiKey_None;
}

/**旧版/特殊键盘布局下 code 为空时，按 event.key 兜底匹配。 */
ImGuiKey browserKeyToImGuiKey(const char* key)
{
    if (key == nullptr || key[0] == '\0')
    {
        return ImGuiKey_None;
    }
    static const struct
    {
        const char* key;
        ImGuiKey imguiKey;
    } kMap[] = {
        {"Tab", ImGuiKey_Tab},
        {"ArrowLeft", ImGuiKey_LeftArrow},
        {"ArrowRight", ImGuiKey_RightArrow},
        {"ArrowUp", ImGuiKey_UpArrow},
        {"ArrowDown", ImGuiKey_DownArrow},
        {"PageUp", ImGuiKey_PageUp},
        {"PageDown", ImGuiKey_PageDown},
        {"Home", ImGuiKey_Home},
        {"End", ImGuiKey_End},
        {"Insert", ImGuiKey_Insert},
        {"Delete", ImGuiKey_Delete},
        {"Backspace", ImGuiKey_Backspace},
        {" ", ImGuiKey_Space},
        {"Enter", ImGuiKey_Enter},
        {"Escape", ImGuiKey_Escape},
        {"Control", ImGuiKey_LeftCtrl},
        {"Shift", ImGuiKey_LeftShift},
        {"Alt", ImGuiKey_LeftAlt},
        {"Meta", ImGuiKey_LeftSuper},
    };
    for (const auto& entry : kMap)
    {
        if (std::strcmp(key, entry.key) == 0)
        {
            return entry.imguiKey;
        }
    }
    return ImGuiKey_None;
}

void updateModifiers(ImGuiIO& io, const EmscriptenKeyboardEvent* event)
{
    io.AddKeyEvent(ImGuiMod_Ctrl, event->ctrlKey != 0);
    io.AddKeyEvent(ImGuiMod_Shift, event->shiftKey != 0);
    io.AddKeyEvent(ImGuiMod_Alt, event->altKey != 0);
    io.AddKeyEvent(ImGuiMod_Super, event->metaKey != 0);
}

/**判断 UTF-8 字符串是否恰好是一个 Unicode 码点（即按键产生了可输入字符）。
 *  命名键如 "Enter"/"Backspace"/"Process" 含多个码点，返回 false。*/
bool isSingleCodepoint(const char* text)
{
    if (text == nullptr || text[0] == '\0')
    {
        return false;
    }
    int codepoints = 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text);
         *p != '\0'; ++p)
    {
        if ((*p & 0xC0) != 0x80)
        {
            ++codepoints;
            if (codepoints > 1)
            {
                return false;
            }
        }
    }
    return codepoints == 1;
}

int browserButtonToImGui(unsigned short button)
{
    // DOM: 0=左键, 1=中键, 2=右键；ImGui: 0=左, 1=右, 2=中
    if (button == 0)
    {
        return ImGuiMouseButton_Left;
    }
    if (button == 2)
    {
        return ImGuiMouseButton_Right;
    }
    if (button == 1)
    {
        return ImGuiMouseButton_Middle;
    }
    return -1;
}

} // namespace

struct ImGUIMainWindow::Impl
{
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE webglContext = 0;
    bool imguiContextCreated = false;
    bool backendsInitialized = false;
    bool quit = false;
    double lastTimeMs = 0.0;
    std::function<void()> drawUiCallback;

    bool hasCentre = false;
    std::vector<std::string> centreWindowNames;
    std::vector<std::string> pendingCentreWindows;
    std::vector<std::string> currentCentreWindows;

    void setCentreWindows(const std::vector<std::string>& windowNames);
    bool initialize();
    bool beginFrame();
    void endFrame();
    void shutdown();

    void drawDockSpace();
    void buildDefaultDockLayout(ImGuiID dockId, const ImVec2& size);
    void updateDisplaySize();

    static EM_BOOL onMouseMove(int eventType,
                               const EmscriptenMouseEvent* event,
                               void* userData);
    static EM_BOOL onMouseDown(int eventType,
                               const EmscriptenMouseEvent* event,
                               void* userData);
    static EM_BOOL onMouseUp(int eventType,
                             const EmscriptenMouseEvent* event,
                             void* userData);
    static EM_BOOL onMouseLeave(int eventType,
                                const EmscriptenMouseEvent* event,
                                void* userData);
    static EM_BOOL onWheel(int eventType,
                           const EmscriptenWheelEvent* event,
                           void* userData);
    static EM_BOOL onKeyDown(int eventType,
                             const EmscriptenKeyboardEvent* event,
                             void* userData);
    static EM_BOOL onKeyUp(int eventType,
                           const EmscriptenKeyboardEvent* event,
                           void* userData);
};

EM_BOOL ImGUIMainWindow::Impl::onMouseMove(
    int, const EmscriptenMouseEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGui::GetIO().AddMousePosEvent(
        static_cast<float>(event->targetX),
        static_cast<float>(event->targetY));
    return EM_FALSE;
}

EM_BOOL ImGUIMainWindow::Impl::onMouseDown(
    int, const EmscriptenMouseEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(
        static_cast<float>(event->targetX),
        static_cast<float>(event->targetY));
    const int button = browserButtonToImGui(event->button);
    if (button >= 0)
    {
        io.AddMouseButtonEvent(button, true);
    }

    // 点击画布时显式聚焦本 iframe 的 canvas：本回调返回 EM_TRUE 会触发
    // preventDefault，在分屏页(iframe 内嵌)场景下浏览器不会自动把键盘焦点
    // 切进 iframe，导致 InputText 无法接收键盘输入。
    EM_ASM({
        var canvas = document.getElementById('canvas');
        if (canvas && typeof canvas.focus === 'function') {
            canvas.focus({ preventScroll: true });
        }
    });
    return EM_TRUE;
}

EM_BOOL ImGUIMainWindow::Impl::onMouseUp(
    int, const EmscriptenMouseEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(
        static_cast<float>(event->targetX),
        static_cast<float>(event->targetY));
    const int button = browserButtonToImGui(event->button);
    if (button >= 0)
    {
        io.AddMouseButtonEvent(button, false);
    }
    return EM_TRUE;
}

EM_BOOL ImGUIMainWindow::Impl::onMouseLeave(
    int, const EmscriptenMouseEvent*, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    return EM_FALSE;
}

EM_BOOL ImGUIMainWindow::Impl::onWheel(
    int, const EmscriptenWheelEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    // 浏览器 deltaY 向下滚为正；ImGui wheel_y<0 表示向下滚
    ImGui::GetIO().AddMouseWheelEvent(
        0.0f, static_cast<float>(-event->deltaY / 100.0));
    return EM_TRUE;
}

EM_BOOL ImGUIMainWindow::Impl::onKeyDown(
    int, const EmscriptenKeyboardEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGuiIO& io = ImGui::GetIO();
    updateModifiers(io, event);

    ImGuiKey key = browserCodeToImGuiKey(event->code);
    if (key == ImGuiKey_None)
    {
        key = browserKeyToImGuiKey(event->key);
    }
    bool handled = false;
    if (key != ImGuiKey_None)
    {
        io.AddKeyEvent(key, true);
        handled = true;
    }

    // 文本输入直接取自 KeyboardEvent.key（考虑 Shift/大小写/AltGr）。
    // 注意：不能用 keypress 回调补充文本——本回调对字母/数字返回 EM_TRUE 会
    // 触发 preventDefault，浏览器随后不再派发 keypress，InputText 将收不到字符。
    const bool shortcutModifier =
        (event->ctrlKey != 0 && event->altKey == 0) || event->metaKey != 0;
    if (!shortcutModifier && isSingleCodepoint(event->key))
    {
        io.AddInputCharactersUTF8(event->key);
        handled = true;
    }
    return handled ? EM_TRUE : EM_FALSE;
}

EM_BOOL ImGUIMainWindow::Impl::onKeyUp(
    int, const EmscriptenKeyboardEvent* event, void*)
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return EM_FALSE;
    }
    ImGuiIO& io = ImGui::GetIO();
    updateModifiers(io, event);

    ImGuiKey key = browserCodeToImGuiKey(event->code);
    if (key == ImGuiKey_None)
    {
        key = browserKeyToImGuiKey(event->key);
    }
    if (key == ImGuiKey_None)
    {
        return EM_FALSE;
    }
    io.AddKeyEvent(key, false);
    return EM_TRUE;
}

void ImGUIMainWindow::Impl::updateDisplaySize()
{
    double cssWidth = 0.0;
    double cssHeight = 0.0;
    emscripten_get_element_css_size(kCanvasSelector, &cssWidth, &cssHeight);
    if (cssWidth < 1.0)
    {
        cssWidth = kFallbackWidth;
    }
    if (cssHeight < 1.0)
    {
        cssHeight = kFallbackHeight;
    }

    double dpr = emscripten_get_device_pixel_ratio();
    if (dpr < 1.0)
    {
        dpr = 1.0;
    }

    // 画布后备缓冲按设备像素设置，CSS 尺寸保持铺满窗口
    const int fbWidth = static_cast<int>(cssWidth * dpr + 0.5);
    const int fbHeight = static_cast<int>(cssHeight * dpr + 0.5);
    int currentWidth = 0;
    int currentHeight = 0;
    if (emscripten_get_canvas_element_size(
            kCanvasSelector, &currentWidth, &currentHeight)
        == EMSCRIPTEN_RESULT_SUCCESS)
    {
        if (currentWidth != fbWidth || currentHeight != fbHeight)
        {
            emscripten_set_canvas_element_size(
                kCanvasSelector, fbWidth, fbHeight);
        }
    }

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(
        static_cast<float>(cssWidth), static_cast<float>(cssHeight));
    io.DisplayFramebufferScale = ImVec2(
        static_cast<float>(dpr), static_cast<float>(dpr));
}

bool ImGUIMainWindow::Impl::initialize()
{
    if (backendsInitialized)
    {
        return true;
    }

    EmscriptenWebGLContextAttributes attributes;
    emscripten_webgl_init_context_attributes(&attributes);
    attributes.alpha = EM_FALSE;
    attributes.depth = EM_FALSE;
    attributes.stencil = EM_FALSE;
    attributes.antialias = EM_TRUE;
    attributes.premultipliedAlpha = EM_FALSE;
    attributes.preserveDrawingBuffer = EM_FALSE;
    attributes.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
    attributes.majorVersion = 2;
    attributes.minorVersion = 0;

    webglContext = emscripten_webgl_create_context(kCanvasSelector, &attributes);
    if (webglContext <= 0)
    {
        ELOG_ERROR("ImGUIMainWindow(web): failed to create WebGL2 context (%d)",
                   static_cast<int>(webglContext));
        return false;
    }
    if (emscripten_webgl_make_context_current(webglContext)
        != EMSCRIPTEN_RESULT_SUCCESS)
    {
        ELOG_ERROR("ImGUIMainWindow(web): make_context_current failed");
        shutdown();
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    imguiContextCreated = true;

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = nullptr; // 浏览器内不持久化 imgui.ini

    ImGUITheme::apply(1.0f);
    if (!ImGUIFonts::load())
    {
        ELOG_WARN("ImGUIMainWindow(web): font load failed, fallback to default");
    }

    updateDisplaySize();

    if (!ImGui_ImplOpenGL3_Init("#version 300 es"))
    {
        ELOG_ERROR("ImGUIMainWindow(web): ImGui_ImplOpenGL3_Init failed");
        shutdown();
        return false;
    }

    // 平台输入回调（鼠标事件绑定到画布；键盘事件绑定到窗口）
    emscripten_set_mousemove_callback(
        kCanvasSelector, this, EM_TRUE, &Impl::onMouseMove);
    emscripten_set_mousedown_callback(
        kCanvasSelector, this, EM_TRUE, &Impl::onMouseDown);
    emscripten_set_mouseup_callback(
        kCanvasSelector, this, EM_TRUE, &Impl::onMouseUp);
    emscripten_set_mouseleave_callback(
        kCanvasSelector, this, EM_TRUE, &Impl::onMouseLeave);
    emscripten_set_wheel_callback(
        kCanvasSelector, this, EM_TRUE, &Impl::onWheel);
    emscripten_set_keydown_callback(
        EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_TRUE, &Impl::onKeyDown);
    emscripten_set_keyup_callback(
        EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_TRUE, &Impl::onKeyUp);

    lastTimeMs = emscripten_get_now();
    backendsInitialized = true;
    ELOG_INFO("ImGUIMainWindow(web): WebGL2 + Dear ImGui %s initialized",
              IMGUI_VERSION);

    // 隐藏 shell.html 的加载遮罩，露出已初始化的画布
    EM_ASM({
        var loading = document.getElementById('loading');
        if (loading) {
            loading.style.display = 'none';
        }
    });
    return true;
}

void ImGUIMainWindow::Impl::buildDefaultDockLayout(
    ImGuiID dockId, const ImVec2& size)
{
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, size);

    // 与桌面端一致的默认停靠布局：Tree(左) / Property(右) / Log(下) / Centre(中)。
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

void ImGUIMainWindow::Impl::drawDockSpace()
{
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

    ImGui::SetNextWindowPos(ImVec2(
        viewport->Pos.x,
        viewport->Pos.y + menuHeight + toolbarHeight));
    ImGui::SetNextWindowSize(ImVec2(
        ImMax(viewport->Size.x, 1.0f),
        ImMax(viewport->Size.y - menuHeight - toolbarHeight, 1.0f)));
    ImGui::SetNextWindowViewport(viewport->ID);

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

    const ImGuiID dockId = ImGui::GetID("EEditorDockSpace");
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const bool hasSavedLayout = ImGui::DockBuilderGetNode(dockId) != nullptr;
    if (!hasSavedLayout && avail.x > 1.0f && avail.y > 1.0f)
    {
        // DockBuilder 必须在节点提交(DockSpace)之前运行。
        buildDefaultDockLayout(dockId, avail);
        pendingCentreWindows.clear();
    }
    else if (!pendingCentreWindows.empty())
    {
        // 运行中新增 centre：补停靠到中心节点形成 tab。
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

bool ImGUIMainWindow::Impl::beginFrame()
{
    if (!backendsInitialized || quit)
    {
        return false;
    }

    updateDisplaySize();

    ImGui_ImplOpenGL3_NewFrame();

    const double now = emscripten_get_now();
    float deltaTime = static_cast<float>((now - lastTimeMs) / 1000.0);
    lastTimeMs = now;
    if (deltaTime <= 0.0f)
    {
        deltaTime = 1.0f / 60.0f;
    }
    if (deltaTime > 0.1f)
    {
        deltaTime = 0.1f;
    }
    ImGui::GetIO().DeltaTime = deltaTime;

    ImGui::NewFrame();

    // DockSpace 必须在各面板窗口提交之前创建。
    drawDockSpace();
    if (drawUiCallback)
    {
        drawUiCallback();
    }
    return true;
}

void ImGUIMainWindow::Impl::endFrame()
{
    ImGui::Render();
    ImDrawData* drawData = ImGui::GetDrawData();
    if (drawData != nullptr
        && drawData->DisplaySize.x > 0.0f
        && drawData->DisplaySize.y > 0.0f)
    {
        ImGui_ImplOpenGL3_RenderDrawData(drawData);
    }
}

void ImGUIMainWindow::Impl::shutdown()
{
    if (backendsInitialized)
    {
        ImGui_ImplOpenGL3_Shutdown();
        backendsInitialized = false;
    }
    if (imguiContextCreated)
    {
        ImGui::DestroyContext();
        imguiContextCreated = false;
    }
    if (webglContext > 0)
    {
        emscripten_webgl_destroy_context(webglContext);
        webglContext = 0;
    }
}

ImGUIMainWindow::ImGUIMainWindow()
    : m_impl(new Impl())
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
    // Web 构建不持久化布局(imgui.ini 关闭)，默认布局每次启动重建，无需重置。
}

void ImGUIMainWindow::requestRedraw()
{
    // Web 端由 emscripten 主循环每帧驱动(EUIMainWindowImgui::tickBegin/End),
    // 不实现按需渲染, 请求为空操作。
}

bool ImGUIMainWindow::pumpEvents()
{
    return true;
}

bool ImGUIMainWindow::needsFrame()
{
    return true;
}

void ImGUIMainWindow::afterFrame()
{
}

bool ImGUIMainWindow::beginFrame()
{
    return m_impl->beginFrame();
}

void ImGUIMainWindow::endFrame()
{
    m_impl->endFrame();
}

void ImGUIMainWindow::shutdown()
{
    m_impl->shutdown();
}

} // namespace PluginUIImgui

#endif // __EMSCRIPTEN__

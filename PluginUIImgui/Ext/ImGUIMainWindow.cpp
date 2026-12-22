#include "ImGUIMainWindow.h"

#include <windows.h>
#include <dwmapi.h>

#include <vulkan/vulkan.h>

#include "imgui.h"
#include "imgui_internal.h" // DockBuilder: 内部 API, 仅在本文件使用
#include "imgui_impl_win32.h"
#include "imgui_impl_vulkan.h"

#include "ImGUIFonts.h"
#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#include <ECommonDefines.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace PluginUIImgui
{

namespace
{

constexpr int kClientWidth = 1280;
constexpr int kClientHeight = 720;
constexpr wchar_t kWindowClassName[] = L"EEditorPluginUIImguiWindow";
constexpr wchar_t kWindowTitle[] = L"PluginUIImgui - Dear ImGui Docking (Vulkan)";
constexpr uint32_t kMinImageCount = 2;

void checkVkResult(VkResult result)
{
    if (result == VK_SUCCESS)
    {
        return;
    }

    std::fprintf(stderr, "[PluginUIImgui] Vulkan error: %d\n", result);
    if (result < 0)
    {
        std::abort();
    }
}

int ImGui_ImplWin32_CreateVkSurface(
    ImGuiViewport* viewport,
    ImU64 vkInstance,
    const void* vkAllocator,
    ImU64* outVkSurface)
{
    VkWin32SurfaceCreateInfoKHR createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    createInfo.hwnd = static_cast<HWND>(viewport->PlatformHandleRaw);
    createInfo.hinstance = GetModuleHandleW(nullptr);

    return static_cast<int>(vkCreateWin32SurfaceKHR(
        reinterpret_cast<VkInstance>(vkInstance),
        &createInfo,
        reinterpret_cast<const VkAllocationCallbacks*>(vkAllocator),
        reinterpret_cast<VkSurfaceKHR*>(outVkSurface)));
}

} // namespace

struct ImGUIMainWindow::Impl
{
    HINSTANCE hInstance = nullptr;
    HWND hwnd = nullptr;
    bool classRegistered = false;
    bool quit = false;

    VkAllocationCallbacks* allocator = nullptr;
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queueFamily = static_cast<uint32_t>(-1);
    VkQueue queue = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    ImGui_ImplVulkanH_Window mainWindowData = {};
    bool swapChainRebuild = false;

    float dpiScale = 1.0f;
    int clientWidth = kClientWidth;
    int clientHeight = kClientHeight;

    bool imguiContextCreated = false;
    bool backendsInitialized = false;

    bool resizePending = false;
    int pendingWidth = 0;
    int pendingHeight = 0;

    bool hasCentre = false;
    bool resetLayoutPending = false;
    std::vector<std::string> centreWindowNames;
    std::vector<std::string> pendingCentreWindows;
    std::vector<std::string> currentCentreWindows;

    void setCentreWindows(const std::vector<std::string>& windowNames);
    void resetLayout();
    bool initialize();
    bool setupVulkan();
    bool setupVulkanWindow();
    void handleResize();
    void renderFrame(ImDrawData* drawData);
    void presentFrame();
    bool processMessages();
    void drawDockSpace();
    void buildDefaultDockLayout(ImGuiID dockId, const ImVec2& size);
    bool beginFrame();
    void endFrame();
    void shutdown();

    LRESULT handleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK wndProc(HWND hWnd, UINT msg,
                                    WPARAM wParam, LPARAM lParam);
};

bool ImGUIMainWindow::Impl::setupVulkan()
{
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "PluginUIImgui";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "EEditor";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_2;

    std::vector<const char*> instanceExtensions = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
    };

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount =
        static_cast<uint32_t>(instanceExtensions.size());
    createInfo.ppEnabledExtensionNames = instanceExtensions.data();

    checkVkResult(vkCreateInstance(&createInfo, allocator, &instance));

    physicalDevice = ImGui_ImplVulkanH_SelectPhysicalDevice(instance);
    if (physicalDevice == VK_NULL_HANDLE)
    {
        return false;
    }

    queueFamily = ImGui_ImplVulkanH_SelectQueueFamilyIndex(physicalDevice);
    if (queueFamily == static_cast<uint32_t>(-1))
    {
        return false;
    }

    const float queuePriority[] = {1.0f};
    VkDeviceQueueCreateInfo queueInfo = {};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = queuePriority;

    const char* deviceExtensions[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    };

    VkDeviceCreateInfo deviceInfo = {};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount =
        static_cast<uint32_t>(sizeof(deviceExtensions) / sizeof(deviceExtensions[0]));
    deviceInfo.ppEnabledExtensionNames = deviceExtensions;

    checkVkResult(vkCreateDevice(
        physicalDevice, &deviceInfo, allocator, &device));
    vkGetDeviceQueue(device, queueFamily, 0, &queue);

    // 字体图集(重建瞬时可能 2 个) + 6 个工具栏图标占 sampled-image 描述符；
    // 原最小值 8 没有余量，分配失败会在后端里直接 abort。
    VkDescriptorPoolSize poolSizes[] = {
        {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
         IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE + 16},
        {VK_DESCRIPTOR_TYPE_SAMPLER,
         IMGUI_IMPL_VULKAN_MINIMUM_SAMPLER_POOL_SIZE},
    };

    VkDescriptorPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    for (const VkDescriptorPoolSize& poolSize : poolSizes)
    {
        poolInfo.maxSets += poolSize.descriptorCount;
    }
    poolInfo.poolSizeCount =
        static_cast<uint32_t>(sizeof(poolSizes) / sizeof(poolSizes[0]));
    poolInfo.pPoolSizes = poolSizes;

    checkVkResult(vkCreateDescriptorPool(
        device, &poolInfo, allocator, &descriptorPool));
    return true;
}

bool ImGUIMainWindow::Impl::setupVulkanWindow()
{
    VkBool32 surfaceSupported = VK_FALSE;
    checkVkResult(vkGetPhysicalDeviceSurfaceSupportKHR(
        physicalDevice, queueFamily, surface, &surfaceSupported));
    if (surfaceSupported != VK_TRUE)
    {
        return false;
    }

    const VkFormat requestFormats[] = {
        VK_FORMAT_B8G8R8A8_UNORM,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_FORMAT_B8G8R8_UNORM,
        VK_FORMAT_R8G8B8_UNORM,
    };
    mainWindowData.Surface = surface;
    mainWindowData.SurfaceFormat = ImGui_ImplVulkanH_SelectSurfaceFormat(
        physicalDevice,
        surface,
        requestFormats,
        static_cast<size_t>(
            sizeof(requestFormats) / sizeof(requestFormats[0])),
        VK_COLORSPACE_SRGB_NONLINEAR_KHR);

    const VkPresentModeKHR presentModes[] = {VK_PRESENT_MODE_FIFO_KHR};
    mainWindowData.PresentMode = ImGui_ImplVulkanH_SelectPresentMode(
        physicalDevice,
        surface,
        presentModes,
        static_cast<size_t>(
            sizeof(presentModes) / sizeof(presentModes[0])));

    ImGui_ImplVulkanH_CreateOrResizeWindow(
        instance,
        physicalDevice,
        device,
        &mainWindowData,
        queueFamily,
        allocator,
        clientWidth,
        clientHeight,
        kMinImageCount,
        0);
    return true;
}

bool ImGUIMainWindow::Impl::initialize()
{
    if (backendsInitialized)
    {
        return true;
    }

    ImGui_ImplWin32_EnableDpiAwareness();

    const POINT primaryPoint = {0, 0};
    const HMONITOR primaryMonitor = MonitorFromPoint(
        primaryPoint, MONITOR_DEFAULTTOPRIMARY);
    dpiScale = ImGui_ImplWin32_GetDpiScaleForMonitor(primaryMonitor);
    if (dpiScale < 1.0f)
    {
        dpiScale = 1.0f;
    }

    clientWidth = static_cast<int>(kClientWidth * dpiScale);
    clientHeight = static_cast<int>(kClientHeight * dpiScale);

    hInstance = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = &Impl::wndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&wc))
    {
        return false;
    }
    classRegistered = true;

    const DWORD windowStyle = WS_OVERLAPPEDWINDOW;
    RECT windowRect = {0, 0, clientWidth, clientHeight};
    AdjustWindowRect(&windowRect, windowStyle, FALSE);

    hwnd = CreateWindowExW(
        0,
        kWindowClassName,
        kWindowTitle,
        windowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        hInstance,
        this);

    if (hwnd == nullptr)
    {
        shutdown();
        return false;
    }

    // Win10/11 深色标题栏；属性 20 失败时回退到旧属性 19。
    {
        BOOL darkMode = TRUE;
        if (FAILED(DwmSetWindowAttribute(
                hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE,
                &darkMode, sizeof(darkMode))))
        {
            DwmSetWindowAttribute(
                hwnd, 19, &darkMode, sizeof(darkMode));
        }
    }

    // 以窗口实际所在监视器的 DPI 为准，重新计算客户区物理尺寸。
    const UINT windowDpi = GetDpiForWindow(hwnd);
    if (windowDpi != 0)
    {
        dpiScale = static_cast<float>(windowDpi) / 96.0f;
        if (dpiScale < 1.0f)
        {
            dpiScale = 1.0f;
        }

        clientWidth = static_cast<int>(kClientWidth * dpiScale);
        clientHeight = static_cast<int>(kClientHeight * dpiScale);

        RECT clientRect = {0, 0, clientWidth, clientHeight};
        AdjustWindowRect(&clientRect, windowStyle, FALSE);
        SetWindowPos(
            hwnd,
            nullptr,
            0,
            0,
            clientRect.right - clientRect.left,
            clientRect.bottom - clientRect.top,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    RECT actualClientRect = {};
    GetClientRect(hwnd, &actualClientRect);
    ELOG_INFO("ImGUIMainWindow DPI scale=%.2f, client=%dx%d",
              dpiScale,
              actualClientRect.right - actualClientRect.left,
              actualClientRect.bottom - actualClientRect.top);

    if (!setupVulkan())
    {
        shutdown();
        return false;
    }

    VkWin32SurfaceCreateInfoKHR surfaceInfo = {};
    surfaceInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surfaceInfo.hwnd = hwnd;
    surfaceInfo.hinstance = hInstance;
    checkVkResult(vkCreateWin32SurfaceKHR(
        instance, &surfaceInfo, allocator, &surface));

    if (!setupVulkanWindow())
    {
        shutdown();
        return false;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    imguiContextCreated = true;

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGUITheme::apply(dpiScale);
    if (!ImGUIFonts::load())
    {
        ELOG_WARN("ImGUIFonts: fallback to ImGui default font");
    }

    if (!ImGui_ImplWin32_Init(hwnd))
    {
        shutdown();
        return false;
    }
    ImGui::GetPlatformIO().Platform_CreateVkSurface =
        ImGui_ImplWin32_CreateVkSurface;

    ImGui_ImplVulkan_InitInfo initInfo = {};
    initInfo.ApiVersion = VK_API_VERSION_1_2;
    initInfo.Instance = instance;
    initInfo.PhysicalDevice = physicalDevice;
    initInfo.Device = device;
    initInfo.QueueFamily = queueFamily;
    initInfo.Queue = queue;
    initInfo.DescriptorPool = descriptorPool;
    initInfo.MinImageCount = kMinImageCount;
    initInfo.ImageCount = mainWindowData.ImageCount;
    initInfo.PipelineInfoMain.RenderPass = mainWindowData.RenderPass;
    initInfo.PipelineInfoMain.Subpass = 0;
    initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    initInfo.Allocator = allocator;
    initInfo.CheckVkResultFn = checkVkResult;

    if (!ImGui_ImplVulkan_Init(&initInfo))
    {
        ImGui_ImplWin32_Shutdown();
        shutdown();
        return false;
    }
    backendsInitialized = true;
    return true;
}

void ImGUIMainWindow::Impl::renderFrame(ImDrawData* drawData)
{
    ImGui_ImplVulkanH_Window* wd = &mainWindowData;
    VkSemaphore imageAcquired =
        wd->FrameSemaphores[wd->SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore renderComplete =
        wd->FrameSemaphores[wd->SemaphoreIndex].RenderCompleteSemaphore;

    VkResult err = vkAcquireNextImageKHR(
        device,
        wd->Swapchain,
        UINT64_MAX,
        imageAcquired,
        VK_NULL_HANDLE,
        &wd->FrameIndex);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
    {
        swapChainRebuild = true;
    }
    if (err == VK_ERROR_OUT_OF_DATE_KHR)
    {
        return;
    }
    if (err != VK_SUBOPTIMAL_KHR)
    {
        checkVkResult(err);
    }

    ImGui_ImplVulkanH_Frame* frame = &wd->Frames[wd->FrameIndex];
    checkVkResult(vkWaitForFences(
        device, 1, &frame->Fence, VK_TRUE, UINT64_MAX));
    checkVkResult(vkResetFences(device, 1, &frame->Fence));
    checkVkResult(vkResetCommandPool(device, frame->CommandPool, 0));

    VkCommandBufferBeginInfo beginInfo = {};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    checkVkResult(vkBeginCommandBuffer(frame->CommandBuffer, &beginInfo));

    const ImVec4 canvas = ImGUITheme::tokens().canvas;
    wd->ClearValue.color.float32[0] = canvas.x;
    wd->ClearValue.color.float32[1] = canvas.y;
    wd->ClearValue.color.float32[2] = canvas.z;
    wd->ClearValue.color.float32[3] = 1.0f;

    VkRenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = wd->RenderPass;
    renderPassInfo.framebuffer = frame->Framebuffer;
    renderPassInfo.renderArea.extent.width = wd->Width;
    renderPassInfo.renderArea.extent.height = wd->Height;
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &wd->ClearValue;
    vkCmdBeginRenderPass(
        frame->CommandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    ImGui_ImplVulkan_RenderDrawData(drawData, frame->CommandBuffer);

    vkCmdEndRenderPass(frame->CommandBuffer);

    VkPipelineStageFlags waitStage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submitInfo = {};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &imageAcquired;
    submitInfo.pWaitDstStageMask = &waitStage;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &frame->CommandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &renderComplete;

    checkVkResult(vkEndCommandBuffer(frame->CommandBuffer));
    checkVkResult(vkQueueSubmit(queue, 1, &submitInfo, frame->Fence));
}

void ImGUIMainWindow::Impl::presentFrame()
{
    if (swapChainRebuild)
    {
        return;
    }

    ImGui_ImplVulkanH_Window* wd = &mainWindowData;
    VkSemaphore renderComplete =
        wd->FrameSemaphores[wd->SemaphoreIndex].RenderCompleteSemaphore;

    VkPresentInfoKHR presentInfo = {};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderComplete;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &wd->Swapchain;
    presentInfo.pImageIndices = &wd->FrameIndex;

    const VkResult err = vkQueuePresentKHR(queue, &presentInfo);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
    {
        swapChainRebuild = true;
    }
    if (err == VK_ERROR_OUT_OF_DATE_KHR)
    {
        return;
    }
    if (err != VK_SUBOPTIMAL_KHR)
    {
        checkVkResult(err);
    }

    wd->SemaphoreIndex =
        (wd->SemaphoreIndex + 1) % wd->SemaphoreCount;
}

bool ImGUIMainWindow::Impl::processMessages()
{
    MSG msg = {};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        if (msg.message == WM_QUIT)
        {
            quit = true;
            break;
        }
    }

    return !quit;
}

void ImGUIMainWindow::Impl::handleResize()
{
    if (!resizePending || !backendsInitialized
        || device == VK_NULL_HANDLE || instance == VK_NULL_HANDLE)
    {
        return;
    }

    resizePending = false;

    if (pendingWidth <= 0 || pendingHeight <= 0)
    {
        return;
    }

    if (pendingWidth == mainWindowData.Width
        && pendingHeight == mainWindowData.Height)
    {
        return;
    }

    vkDeviceWaitIdle(device);

    ImGui_ImplVulkan_SetMinImageCount(kMinImageCount);
    ImGui_ImplVulkanH_CreateOrResizeWindow(
        instance,
        physicalDevice,
        device,
        &mainWindowData,
        queueFamily,
        allocator,
        pendingWidth,
        pendingHeight,
        kMinImageCount,
        0);

    mainWindowData.FrameIndex = 0;
    swapChainRebuild = false;
}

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

    if (swapChainRebuild && hwnd != nullptr)
    {
        RECT clientRect = {};
        if (GetClientRect(hwnd, &clientRect))
        {
            pendingWidth = clientRect.right - clientRect.left;
            pendingHeight = clientRect.bottom - clientRect.top;
            resizePending = true;
        }
    }

    handleResize();

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // DockSpace 必须在各面板窗口提交之前创建。
    drawDockSpace();
    return true;
}

void ImGUIMainWindow::Impl::endFrame()
{
    ImGui::Render();
    ImDrawData* drawData = ImGui::GetDrawData();

    if (drawData->DisplaySize.x > 0.0f && drawData->DisplaySize.y > 0.0f)
    {
        renderFrame(drawData);
        presentFrame();
    }
}

LRESULT ImGUIMainWindow::Impl::handleMessage(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SIZE && wParam != SIZE_MINIMIZED)
    {
        pendingWidth = LOWORD(lParam);
        pendingHeight = HIWORD(lParam);
        resizePending = pendingWidth > 0 && pendingHeight > 0;
        return 0;
    }

    if (ImGui::GetCurrentContext() != nullptr
        && ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    {
        return true;
    }

    if (msg == WM_DESTROY)
    {
        quit = true;
        return 0;
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK ImGUIMainWindow::Impl::wndProc(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCCREATE)
    {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(
            hWnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(createStruct->lpCreateParams));
    }

    auto* self = reinterpret_cast<Impl*>(
        GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    if (self != nullptr)
    {
        return self->handleMessage(hWnd, msg, wParam, lParam);
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void ImGUIMainWindow::Impl::shutdown()
{
    if (device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(device);
    }

    if (backendsInitialized)
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplWin32_Shutdown();
        backendsInitialized = false;
    }

    if (imguiContextCreated)
    {
        ImGui::DestroyContext();
        imguiContextCreated = false;
    }

    if (instance != VK_NULL_HANDLE && device != VK_NULL_HANDLE)
    {
        ImGui_ImplVulkanH_DestroyWindow(
            instance, device, &mainWindowData, allocator);
    }

    if (surface != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(instance, surface, allocator);
        surface = VK_NULL_HANDLE;
    }

    if (descriptorPool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(device, descriptorPool, allocator);
        descriptorPool = VK_NULL_HANDLE;
    }

    if (device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(device, allocator);
        device = VK_NULL_HANDLE;
    }

    if (instance != VK_NULL_HANDLE)
    {
        vkDestroyInstance(instance, allocator);
        instance = VK_NULL_HANDLE;
    }

    if (hwnd != nullptr)
    {
        DestroyWindow(hwnd);
        hwnd = nullptr;
    }

    if (classRegistered)
    {
        UnregisterClassW(kWindowClassName, hInstance);
        classRegistered = false;
    }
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
    m_impl->endFrame();
}

void ImGUIMainWindow::shutdown()
{
    m_impl->shutdown();
}

} // namespace PluginUIImgui

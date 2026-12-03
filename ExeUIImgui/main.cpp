#include <windows.h>
#include <d3d11.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

namespace
{

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_deviceContext = nullptr;
IDXGISwapChain* g_swapChain = nullptr;
ID3D11RenderTargetView* g_renderTargetView = nullptr;

constexpr int kClientWidth = 1280;
constexpr int kClientHeight = 720;
constexpr wchar_t kWindowClassName[] = L"EEditorUIImguiWindow";

bool CreateDeviceD3D(HWND hwnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = kClientWidth;
    sd.BufferDesc.Height = kClientHeight;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_0,
    };
    UINT featureLevelCount = static_cast<UINT>(
        sizeof(featureLevels) / sizeof(featureLevels[0]));

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        featureLevels,
        featureLevelCount,
        D3D11_SDK_VERSION,
        &sd,
        &g_swapChain,
        &g_device,
        nullptr,
        &g_deviceContext);

    if (FAILED(hr))
    {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            0,
            featureLevels,
            featureLevelCount,
            D3D11_SDK_VERSION,
            &sd,
            &g_swapChain,
            &g_device,
            nullptr,
            &g_deviceContext);
    }

    return SUCCEEDED(hr);
}

bool CreateRenderTarget()
{
    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
    {
        return false;
    }

    const HRESULT hr = g_device->CreateRenderTargetView(
        backBuffer, nullptr, &g_renderTargetView);
    backBuffer->Release();
    return SUCCEEDED(hr);
}

void CleanupRenderTarget()
{
    if (g_renderTargetView)
    {
        g_renderTargetView->Release();
        g_renderTargetView = nullptr;
    }
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();

    if (g_swapChain)
    {
        g_swapChain->Release();
        g_swapChain = nullptr;
    }
    if (g_deviceContext)
    {
        g_deviceContext->Release();
        g_deviceContext = nullptr;
    }
    if (g_device)
    {
        g_device->Release();
        g_device = nullptr;
    }
}

void DrawUI()
{
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

    ImGui::Begin("EEditor ImGui");
    ImGui::TextUnformatted("Dear ImGui docking UI is running.");
    ImGui::Separator();

    static float value = 0.5f;
    ImGui::SliderFloat("Value", &value, 0.0f, 1.0f);

    static int clickCount = 0;
    if (ImGui::Button("Click Me"))
    {
        ++clickCount;
    }
    ImGui::SameLine();
    ImGui::Text("Clicks: %d", clickCount);

    ImGui::Separator();
    if (ImGui::Button("Quit"))
    {
        PostQuitMessage(0);
    }
    ImGui::End();

    ImGui::Begin("Dock Window");
    ImGui::TextUnformatted("Drag this window into the dockspace.");
    ImGui::TextUnformatted("It can be docked and resized.");
    ImGui::End();
}

} // namespace

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    {
        return true;
    }

    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
    ImGui_ImplWin32_EnableDpiAwareness();

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&wc))
    {
        return 1;
    }

    const DWORD windowStyle = WS_OVERLAPPEDWINDOW
                            & ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    RECT windowRect = {0, 0, kClientWidth, kClientHeight};
    AdjustWindowRect(&windowRect, windowStyle, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        kWindowClassName,
        L"EEditor ImGui Docking",
        windowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (hwnd == nullptr)
    {
        UnregisterClassW(kWindowClassName, hInstance);
        return 1;
    }

    if (!CreateDeviceD3D(hwnd) || !CreateRenderTarget())
    {
        CleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(kWindowClassName, hInstance);
        MessageBoxW(nullptr, L"Failed to create D3D11 device/swap chain.",
                    L"EEditor ImGui", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_deviceContext);

    bool done = false;
    while (!done)
    {
        MSG msg = {};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
            {
                done = true;
            }
        }

        if (done)
        {
            break;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        DrawUI();

        ImGui::Render();

        const float clearColor[4] = {0.08f, 0.09f, 0.11f, 1.0f};
        g_deviceContext->OMSetRenderTargets(1, &g_renderTargetView, nullptr);
        g_deviceContext->ClearRenderTargetView(g_renderTargetView, clearColor);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_swapChain->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(kWindowClassName, hInstance);
    return 0;
}

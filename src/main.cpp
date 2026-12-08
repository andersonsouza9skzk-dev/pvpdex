// Dear ImGui: standalone example application for DirectX 11

// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).
// - Introduction, links and more at the top of imgui.cpp

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>

// Data
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Main code
int main(int, char**)
{
    ::FreeConsole();
    // Create application window
    //ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ImGui Example", nullptr };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"pvpdex", WS_POPUP, 100, 100, 860, 560, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Global menu toggle; no game memory access.
    if (!RegisterHotKey(hwnd, 1, MOD_NOREPEAT, VK_INSERT)) {
        MessageBoxW(hwnd, L"INSERT is already registered by another application.", L"pvpdex", MB_OK | MB_ICONERROR);
        CleanupDeviceD3D(); DestroyWindow(hwnd); UnregisterClassW(wc.lpszClassName, wc.hInstance); return 1;
    }
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

ImGuiStyle& style = ImGui::GetStyle();

style.WindowRounding = 12.0f;
style.ChildRounding = 8.0f;
style.FrameRounding = 6.0f;
style.GrabRounding = 6.0f;
style.ScrollbarRounding = 8.0f;
style.WindowBorderSize = 0.0f;
style.FrameBorderSize = 0.0f;
style.WindowPadding = ImVec2(18, 18);
style.ChildBorderSize = 0;
style.ChildRounding = 14;
style.FrameRounding = 14;
style.FramePadding = ImVec2(12, 8);
style.ItemSpacing = ImVec2(10, 12);

ImVec4* c = style.Colors;

c[ImGuiCol_WindowBg] = ImVec4(0.045f, 0.045f, 0.055f, 1);
c[ImGuiCol_ChildBg] = ImVec4(0.075f, 0.075f, 0.09f, 1);
c[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.12f, 0.15f, 1);
c[ImGuiCol_Button] = ImVec4(0.12f, 0.12f, 0.15f, 1);
c[ImGuiCol_ButtonHovered] = ImVec4(0.32f, 0.23f, 0.48f, 1);
c[ImGuiCol_ButtonActive] = ImVec4(0.48f, 0.32f, 0.75f, 1);
c[ImGuiCol_CheckMark] = ImVec4(0.65f, 0.48f, 1.0f, 1);
c[ImGuiCol_SliderGrab] = ImVec4(0.65f, 0.48f, 1.0f, 1);
c[ImGuiCol_Header] = ImVec4(0.25f, 0.18f, 0.38f, 1);
    //ImGui::StyleColorsLight();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    io.IniFilename = nullptr;
    if (GetFileAttributesW(L"C:\\Windows\\Fonts\\segoeui.ttf") != INVALID_FILE_ATTRIBUTES)
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
    else
        io.Fonts->AddFontDefault();
    ImVec4 clear_color(0.045f, 0.045f, 0.055f, 1.0f);
    int tab = 0;
    bool showFps = true;
    float accent[3] = {0.65f, 0.48f, 1.0f};

    bool vsync = true;
    bool showClicks = true;
    int duration = 10;
    float bestCps = 0.0f;
    int clicks = 0;
    double start = 0;
    // Main loop
    bool done = false;
    while (!done)
    {
        // Poll and handle messages (inputs, window resize, etc.)
        // See the WndProc() function below for our to dispatch events to the Win32 backend.
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            if (msg.message == WM_HOTKEY && msg.wParam == 1) {
                if (IsWindowVisible(hwnd) && !IsIconic(hwnd)) ShowWindow(hwnd, SW_HIDE);
                else { ShowWindow(hwnd, SW_RESTORE); SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW); SetForegroundWindow(hwnd); }
                continue;
            }
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) { Sleep(25); continue; }

        // Handle window being minimized or screen locked
        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        // Handle window resize (we don't resize directly in the WM_SIZE handler)
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("pvpdex", nullptr, ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
        ImGui::TextColored(ImVec4(accent[0], accent[1], accent[2], 1), "P V P D E X");
        ImGui::SameLine();
        ImGui::TextDisabled(" / PRIVATE EDITION");
        ImGui::SameLine(ImGui::GetWindowWidth() - 100);
        if (ImGui::Button("_", ImVec2(32, 28))) ShowWindow(hwnd, SW_HIDE);
        ImGui::SameLine();
        if (ImGui::Button("X", ImVec2(32, 28))) done = true;
        ImGui::Separator();
        ImGui::BeginChild("Sidebar", ImVec2(180, -35), ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::TextDisabled("   WORKSPACE");
        ImGui::Spacing();
        const char* tabs[] = {"Dashboard", "Practice", "Visuals", "Controls", "Settings"};
        for (int i = 0; i < 5; ++i) {
            ImGui::PushStyleColor(ImGuiCol_Button, tab == i ? ImVec4(accent[0]*0.35f, accent[1]*0.35f, accent[2]*0.35f, 1) : ImVec4(0.09f,0.09f,0.11f,1));
            if (ImGui::Button(tabs[i], ImVec2(-1, 42))) tab = i;
            ImGui::PopStyleColor();
        }
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("Content", ImVec2(0, -35), ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::SetWindowFontScale(1.35f);
        ImGui::TextUnformatted(tabs[tab]);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextDisabled("PVPDEX / LOCAL WORKSPACE");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        switch (tab) {
        case 0:
            ImGui::Text("Minecraft Java 1.8.9");
            ImGui::TextDisabled("CMClient profile - external companion");
            ImGui::Spacing();
            ImGui::Text("LOCAL PRACTICE");
            ImGui::TextDisabled("Manual speed test and interface settings");
            ImGui::Spacing();
            if (ImGui::Button("Open click practice", ImVec2(-1, 48))) tab = 1;
            break;
        case 1: {
            double now = ImGui::GetTime();
            double elapsed = start > 0 ? now - start : 0;
            ImGui::TextDisabled("Manual click speed test");
            if (ImGui::SliderInt("Seconds", &duration, 5, 20)) { start = 0; clicks = 0; }
            if (ImGui::Button("Reset test", ImVec2(-1, 36))) { clicks = 0; start = 0; }
            if (ImGui::Button("CLICK HERE", ImVec2(-1, 105))) {
                if (start == 0) { start = now; clicks = 0; }
                if (now - start < duration) ++clicks;
            }
            ImGui::ProgressBar((float)(elapsed > duration ? 1 : elapsed / duration), ImVec2(-1, 8), "");
            if (showClicks) ImGui::Text("Clicks: %d", clicks);
            ImGui::Text("CPS: %.1f", elapsed > 0.1 ? clicks / (elapsed > duration ? duration : elapsed) : 0.0);
            if (elapsed >= duration && clicks / (float)duration > bestCps) bestCps = clicks / (float)duration;
            ImGui::Text("Best completed test: %.1f CPS", bestCps);
            break;
        }
        case 2:
            ImGui::Checkbox("Show interface FPS", &showFps);
            ImGui::Checkbox("Show click count", &showClicks);
            ImGui::Checkbox("Vertical sync", &vsync);
            break;
        case 3:
            ImGui::TextWrapped("INSERT: show or hide the menu globally. Drag the top bar to move it. Use Minecraft in windowed mode.");
            break;
        case 4:
            ImGui::ColorEdit3("Accent color", accent, ImGuiColorEditFlags_NoInputs);
            if (ImGui::Button("Reset appearance", ImVec2(-1, 40))) { accent[0]=0.65f; accent[1]=0.48f; accent[2]=1.0f; }
            break;
        }
        ImGui::EndChild();
        ImGui::Separator();
        ImGui::TextDisabled("pvpdex / v4.0");
        if (showFps) { ImGui::SameLine(); ImGui::TextDisabled("%.0f UI FPS", io.Framerate); }
        ImGui::End();
        ImGui::GetStyle().Colors[ImGuiCol_SliderGrab] = ImVec4(accent[0], accent[1], accent[2], 1);
        ImGui::GetStyle().Colors[ImGuiCol_CheckMark] = ImVec4(accent[0], accent[1], accent[2], 1);
        ImGui::GetStyle().Colors[ImGuiCol_Header] = ImVec4(accent[0], accent[1], accent[2], 0.35f);

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        HRESULT hr = g_pSwapChain->Present(vsync ? 1 : 0, 0);   // Present with vsync
        //HRESULT hr = g_pSwapChain->Present(0, 0); // Present without vsync
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    UnregisterHotKey(hwnd, 1);
    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Helper functions

bool CreateDeviceD3D(HWND hWnd)
{
    // Setup swap chain
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    //createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_NCHITTEST: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        ScreenToClient(hWnd, &pt);
        RECT rc; GetClientRect(hWnd, &rc);
        if (pt.y >= 0 && pt.y < 48 && pt.x < rc.right - 110) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

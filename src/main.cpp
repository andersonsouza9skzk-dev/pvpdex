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

    // Show the window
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

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <d3d9.h>
#include <iostream>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx9.h"
#include "DxWinMem.h"
#include "Draw.h"

#pragma comment(lib, "dwmapi.lib")

// DirectX 9 globals
static LPDIRECT3D9              g_pD3D = nullptr;
static LPDIRECT3DDEVICE9        g_pd3dDevice = nullptr;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static D3DPRESENT_PARAMETERS    g_d3dpp = {};

// Forward declarations
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void ResetDevice();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// External ImGui Win32 handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Screen dimensions (default to full screen, will be updated when attached)
static int g_ScreenWidth = GetSystemMetrics(SM_CXSCREEN);
static int g_ScreenHeight = GetSystemMetrics(SM_CYSCREEN);
static int g_ScreenX = 0;
static int g_ScreenY = 0;

// Application state
struct AppState {
    bool showMenu = true;
    bool attached = false;
    char processName[256] = "App.exe";
    
    // Target window handle
    HWND targetWindow = nullptr;
    
    // Memory values
    uintptr_t baseAddress = 0;
    int readOffset = 0xFFF;
    int readValue = 0;
    float writeOffset = 0xAAA;
    float writeValue = 100.0f;
    
    // Pattern scan
    char pattern[256] = "48 8B 05 ?? ?? ?? ??";
    uintptr_t patternResult = 0;
    
    // DrawList demo
    bool showDrawListDemo = true;
    
    // Cached ImGui window bounds for hit-testing
    ImVec2 menuPos = ImVec2(0, 0);
    ImVec2 menuSize = ImVec2(0, 0);
    
    // Unique pointer for memory access
    std::unique_ptr<DxWinMem> mem;
};

static AppState g_state;

// Callback for EnumWindows to find target process window
struct EnumWindowsData {
    DWORD processId;
    HWND resultWindow;
};

BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    EnumWindowsData* data = reinterpret_cast<EnumWindowsData*>(lParam);
    DWORD windowPid;
    GetWindowThreadProcessId(hwnd, &windowPid);
    
    if (windowPid == data->processId) {
        // Check if it's a visible main window
        if (IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
            RECT rect;
            GetWindowRect(hwnd, &rect);
            // Check if window has reasonable size
            if ((rect.right - rect.left) > 100 && (rect.bottom - rect.top) > 100) {
                data->resultWindow = hwnd;
                return FALSE;  // Stop enumeration
            }
        }
    }
    return TRUE;  // Continue enumeration
}

// Find the main window of a process
HWND FindProcessWindow(DWORD processId) {
    EnumWindowsData data = { processId, nullptr };
    EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&data));
    return data.resultWindow;
}

// Update overlay position/size to match target window
void UpdateOverlayToTargetWindow(HWND overlayHwnd) {
    if (!g_state.attached || !g_state.mem) return;
    
    // Find target window if not found yet
    if (!g_state.targetWindow || !IsWindow(g_state.targetWindow)) {
        g_state.targetWindow = FindProcessWindow(g_state.mem->getProcessId());
    }
    
    if (g_state.targetWindow && IsWindow(g_state.targetWindow)) {
        RECT rect;
        if (GetWindowRect(g_state.targetWindow, &rect)) {
            int newX = rect.left;
            int newY = rect.top;
            int newWidth = rect.right - rect.left;
            int newHeight = rect.bottom - rect.top;
            
            // Only update if changed
            if (newX != g_ScreenX || newY != g_ScreenY || 
                newWidth != g_ScreenWidth || newHeight != g_ScreenHeight) {
                g_ScreenX = newX;
                g_ScreenY = newY;
                g_ScreenWidth = newWidth;
                g_ScreenHeight = newHeight;
                
                // Move and resize overlay
                SetWindowPos(overlayHwnd, HWND_TOPMOST, g_ScreenX, g_ScreenY, 
                             g_ScreenWidth, g_ScreenHeight, SWP_NOACTIVATE);
            }
        }
    }
}

void RenderDrawList() {
    if (!g_state.showDrawListDemo) return;
    
    Draw::Begin();
    
    // Info text
    Draw::Text(10, 10, IM_COL32(255, 255, 255, 255), "DxWinMem External Overlay");
    Draw::Text(10, 30, IM_COL32(255, 255, 0, 255), "Press INSERT to toggle menu");
}

void RenderMenu() {
    if (!g_state.showMenu) {
        g_state.menuSize = ImVec2(0, 0);  // Reset bounds when hidden
        return;
    }
    
    ImGui::SetNextWindowSize(ImVec2(450, 450), ImGuiCond_FirstUseEver);
    ImGui::Begin("DxWinMem - External Overlay", &g_state.showMenu, ImGuiWindowFlags_NoCollapse);
    
    // Cache window bounds for hit-testing
    g_state.menuPos = ImGui::GetWindowPos();
    g_state.menuSize = ImGui::GetWindowSize();
    
    // Process Attachment Section
    ImGui::SeparatorText("Process");
    ImGui::InputText("Process Name", g_state.processName, sizeof(g_state.processName));
    
    if (!g_state.attached) {
        if (ImGui::Button("Attach", ImVec2(100, 0))) {
            try {
                g_state.mem = std::make_unique<DxWinMem>(g_state.processName);
                g_state.attached = true;
                g_state.baseAddress = g_state.mem->getBaseAddr();
            } catch (const std::exception& e) {
                g_state.attached = false;
            }
        }
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Attached!");
        ImGui::SameLine();
        if (ImGui::Button("Detach", ImVec2(100, 0))) {
            g_state.mem.reset();
            g_state.attached = false;
            g_state.baseAddress = 0;
            g_state.targetWindow = nullptr;
        }
        
        ImGui::Text("PID: %lu", g_state.mem->getProcessId());
        ImGui::Text("Base Address: 0x%llX", g_state.baseAddress);
    }
    
    ImGui::Spacing();
    
    // Memory Read Section
    ImGui::SeparatorText("Read Memory");
    ImGui::InputInt("Read Offset (hex)", &g_state.readOffset, 1, 100, ImGuiInputTextFlags_CharsHexadecimal);
    
    if (g_state.attached && ImGui::Button("Read Int")) {
        g_state.readValue = g_state.mem->read<int>(g_state.baseAddress + g_state.readOffset);
    }
    ImGui::SameLine();
    ImGui::Text("Value: %d (0x%X)", g_state.readValue, g_state.readValue);
    
    ImGui::Spacing();
    
    // Memory Write Section
    ImGui::SeparatorText("Write Memory");
    ImGui::InputFloat("Write Offset (hex)", &g_state.writeOffset, 1.0f, 100.0f, "0x%.0f");
    ImGui::InputFloat("Write Value", &g_state.writeValue);
    
    if (g_state.attached && ImGui::Button("Write Float")) {
        g_state.mem->write<float>(g_state.baseAddress + static_cast<uintptr_t>(g_state.writeOffset), g_state.writeValue);
    }
    
    ImGui::Spacing();
    
    // Pattern Scan Section
    ImGui::SeparatorText("Pattern Scan");
    ImGui::InputText("Pattern", g_state.pattern, sizeof(g_state.pattern));
    
    if (g_state.attached && ImGui::Button("Scan")) {
        g_state.patternResult = g_state.mem->searchPattern(g_state.pattern);
    }
    ImGui::SameLine();
    if (g_state.patternResult != 0) {
        ImGui::Text("Found: 0x%llX", g_state.patternResult);
    } else {
        ImGui::Text("Not found");
    }
    
    ImGui::Spacing();
    
    // DrawList Section
    ImGui::SeparatorText("DrawList");
    ImGui::Checkbox("Show DrawList Demo", &g_state.showDrawListDemo);
    ImGui::TextDisabled("Renders crosshair and ESP-style boxes");
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("Press INSERT to toggle menu");
    ImGui::TextDisabled("Press END to exit");
    
    ImGui::End();
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hInstance; (void)hPrevInstance; (void)lpCmdLine; (void)nCmdShow;
    
    // Create transparent overlay window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"DxWinMemOverlay", nullptr };
    RegisterClassExW(&wc);
    
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED,  // No WS_EX_TRANSPARENT - menu starts interactive
        wc.lpszClassName,
        L"DxWinMem Overlay",
        WS_POPUP,
        0, 0, g_ScreenWidth, g_ScreenHeight,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    // Make window transparent
    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    
    // Extend frame into client area for transparency
    MARGINS margin = { -1 };
    DwmExtendFrameIntoClientArea(hwnd, &margin);

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show window
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // Setup ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup ImGui style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Alpha = 0.95f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.15f, 0.95f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.2f, 0.2f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.3f, 0.3f, 0.5f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.3f, 0.4f, 0.6f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.4f, 0.5f, 0.7f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.2f, 0.3f, 0.5f, 1.0f);

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);

    // Main loop
    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Handle resize
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            g_d3dpp.BackBufferWidth = g_ResizeWidth;
            g_d3dpp.BackBufferHeight = g_ResizeHeight;
            g_ResizeWidth = g_ResizeHeight = 0;
            ResetDevice();
        }

        // Toggle menu with INSERT key
        if (GetAsyncKeyState(VK_INSERT) & 1) {
            g_state.showMenu = !g_state.showMenu;
        }
        
        // Update overlay to match target window position/size
        UpdateOverlayToTargetWindow(hwnd);
        
        // Dynamic click-through: check if mouse is over the menu
        if (g_state.showMenu && g_state.menuSize.x > 0 && g_state.menuSize.y > 0) {
            POINT mousePos;
            GetCursorPos(&mousePos);
            ScreenToClient(hwnd, &mousePos);
            
            float mx = static_cast<float>(mousePos.x);
            float my = static_cast<float>(mousePos.y);
            
            bool mouseOverMenu = (mx >= g_state.menuPos.x && 
                                  mx <= g_state.menuPos.x + g_state.menuSize.x &&
                                  my >= g_state.menuPos.y && 
                                  my <= g_state.menuPos.y + g_state.menuSize.y);
            
            LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
            bool isTransparent = (exStyle & WS_EX_TRANSPARENT) != 0;
            
            if (mouseOverMenu && isTransparent) {
                // Mouse over menu - make interactive
                SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle & ~WS_EX_TRANSPARENT);
            } else if (!mouseOverMenu && !isTransparent) {
                // Mouse not over menu - make click-through
                SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle | WS_EX_TRANSPARENT);
            }
        } else {
            // Menu hidden - always click-through
            LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
            if (!(exStyle & WS_EX_TRANSPARENT)) {
                SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle | WS_EX_TRANSPARENT);
            }
        }
        
        // Exit with END key
        if (GetAsyncKeyState(VK_END) & 1) {
            done = true;
        }

        // Start ImGui frame
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render DrawList (background layer)
        RenderDrawList();
        
        // Render menu
        RenderMenu();

        // Rendering
        ImGui::EndFrame();
        g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        
        // Clear with transparent color
        g_pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
        
        if (g_pd3dDevice->BeginScene() >= 0) {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }
        
        HRESULT result = g_pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
        if (result == D3DERR_DEVICELOST && g_pd3dDevice->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
            ResetDevice();
    }

    // Cleanup
    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
        return false;

    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed = TRUE;
    g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat = D3DFMT_A8R8G8B8;
    g_d3dpp.BackBufferWidth = g_ScreenWidth;
    g_d3dpp.BackBufferHeight = g_ScreenHeight;
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
        return false;

    return true;
}

void CleanupDeviceD3D() {
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
    if (g_pD3D) { g_pD3D->Release(); g_pD3D = nullptr; }
}

void ResetDevice() {
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
    if (hr == D3DERR_INVALIDCALL)
        IM_ASSERT(0);
    ImGui_ImplDX9_CreateDeviceObjects();
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

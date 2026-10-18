#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <dwmapi.h>
#include <iostream>
#include "GuiMain.h"
#include "esp.h"
#include "GetProccessId.h"
#include "GetModuleBaseAddres.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dwmapi.lib")

static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_context = nullptr;
static IDXGISwapChain* g_swapChain = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static ID3D11BlendState* g_blendState = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

void CreateRenderTarget() {
    ID3D11Texture2D* backBuffer = nullptr;
    g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    g_device->CreateRenderTargetView(backBuffer, nullptr, &g_rtv);
    backBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
}

LRESULT WINAPI WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {




    if (msg == WM_NCHITTEST && !GuiIsMenuOpen())
        return HTTRANSPARENT;

    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return true;
    if (msg == WM_SIZE && g_device && wParam != SIZE_MINIMIZED) {
        CleanupRenderTarget();
        g_swapChain->ResizeBuffers(0, LOWORD(lParam), HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
        CreateRenderTarget();
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void RenderUI() {
    GuiMainDraw();
}



constexpr LONG_PTR OVERLAY_BASE_STYLE =
    WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED;



void UpdateClickThrough(HWND hwnd) {
    const LONG_PTR want = OVERLAY_BASE_STYLE |
                          (GuiIsMenuOpen() ? 0 : WS_EX_TRANSPARENT);

    if (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) == want) return;



    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, want);


    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

int main() {
    SetConsoleOutputCP(CP_UTF8);


    std::cout << "[*] Waiting for cs2.exe..." << std::endl;
    DWORD pid = 0;
    while (!pid) {
        pid = GetProcessIdByName(L"cs2.exe");
        Sleep(1000);
    }
    std::cout << "[+] cs2.exe found: " << pid << std::endl;

    HANDLE process = OpenProcess(PROCESS_VM_READ, FALSE, pid);
    if (!process) {
        std::cout << "[!] OpenProcess failed" << std::endl;
        return 1;
    }

    uintptr_t clientBase = GetBaseAddress(pid, L"client.dll");
    if (!clientBase) {
        std::cout << "[!] client.dll not found" << std::endl;
        CloseHandle(process);
        return 1;
    }
    std::cout << "[+] client.dll: 0x" << std::hex << clientBase << std::endl;
    Esp::Attach(process, clientBase);

    HWND gameWindow = FindWindowW(L"SDL_app", L"Counter-Strike 2");
    if (!gameWindow) gameWindow = GetForegroundWindow();

    RECT gameRect{};
    GetClientRect(gameWindow, &gameRect);
    POINT gameOrigin{ 0, 0 };
    ClientToScreen(gameWindow, &gameOrigin);
    int overlayW = gameRect.right - gameRect.left;
    int overlayH = gameRect.bottom - gameRect.top;
    if (overlayW <= 0 || overlayH <= 0) {
        overlayW = GetSystemMetrics(SM_CXSCREEN);
        overlayH = GetSystemMetrics(SM_CYSCREEN);
        gameOrigin = POINT{ 0, 0 };
    }

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0, 0, GetModuleHandleW(nullptr),
                       nullptr, nullptr, nullptr, nullptr, L"ImGuiApp", nullptr };
    RegisterClassExW(&wc);




    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        wc.lpszClassName, L"Dear ImGui", WS_POPUP,
        gameOrigin.x, gameOrigin.y, overlayW, overlayH,
        nullptr, nullptr, wc.hInstance, nullptr
    );



    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &sd, &g_swapChain, &g_device, nullptr, &g_context) != S_OK)
        return 1;
    CreateRenderTarget();

    MARGINS margins = { -1 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    g_device->CreateBlendState(&blendDesc, &g_blendState);

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);

    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) running = false;
        }
        if (!running) break;


        if (gameWindow && IsWindow(gameWindow)) {
            RECT r{};
            GetClientRect(gameWindow, &r);
            POINT p{ 0, 0 };
            ClientToScreen(gameWindow, &p);
            int w = r.right - r.left;
            int h = r.bottom - r.top;
            if (w > 0 && h > 0) {
                if (w != overlayW || h != overlayH) {
                    overlayW = w;
                    overlayH = h;
                    g_swapChain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
                    CreateRenderTarget();
                }
                SetWindowPos(hwnd, HWND_TOPMOST, p.x, p.y, w, h,
                             SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
        }



        UpdateClickThrough(hwnd);

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        RenderUI();

        ImGui::Render();

        const float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
        g_context->ClearRenderTargetView(g_rtv, clear);

        g_context->OMSetBlendState(g_blendState, nullptr, 0xffffffff);

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swapChain->Present(1, 0);
    }

    Esp::Shutdown();

    if (g_blendState) g_blendState->Release();

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupRenderTarget();
    g_swapChain->Release();
    g_context->Release();
    g_device->Release();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

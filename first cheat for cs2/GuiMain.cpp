#include "GuiMain.h"
#include "esp.h"
#include "imgui/imgui.h"
#include <windows.h>
#include "aim.hpp"

static bool menu = false;
static bool esp = false;
static bool aim = false;

void GuiMainDraw() {
    if (GetAsyncKeyState(VK_INSERT) & 1) {
        menu = !menu;
    }

    if (menu) {
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.85f);

        ImGui::Begin("n1kitoncheatcs2", nullptr,
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        ImGui::Checkbox("Esp", &esp);

        ImGui::Checkbox("Aim", &aim);
        if (aim) {
            ImGui::SliderFloat("FOV", &aimCfg.fov, 1.0f, 60.0f, "%.0f");
            const char* hitboxes[] = { "Head", "Neck", "Chest" };
            ImGui::Combo("Hitbox", &aimCfg.hitbox, hitboxes, 3);
            const char* keys[] = { "RMB", "LMB", "Always" };
            ImGui::Combo("Key", &aimCfg.keyMode, keys, 3);
            ImGui::SliderFloat("Speed", &aimCfg.speed, 3.0f, 50.0f, "%.0f");
            ImGui::SliderFloat("MaxRotate", &aimCfg.maxRotate, 10.0f, 150.0f, "%.0f");
            ImGui::Checkbox("Visible only", &aimCfg.visibleOnly);
            ImGui::Checkbox("No teammates", &aimCfg.ignoreTeam);
            ImGui::Checkbox("Jitter", &aimCfg.jitter);
            ImGui::Checkbox("FOV circle", &aimCfg.showFov);
            ImGui::Checkbox("FOV fill", &aimCfg.fovFill);
            ImGui::Checkbox("Center dot", &aimCfg.showDot);
        }

        ImGui::Separator();
        Esp::Status st = Esp::GetStatus();
        ImGui::Text("attached: %s", st.attached ? "yes" : "no");
        ImGui::Text("client:   0x%llX", (unsigned long long)st.clientBase);
        ImGui::Text("entities: 0x%llX", (unsigned long long)st.entityList);
        ImGui::Text("players:  %d", st.players);
        ImGui::Text("team:     %d", st.localTeam);

        ImGui::Separator();
        ImGui::TextUnformatted("-- input diagnostics --");

        const ImGuiIO& io = ImGui::GetIO();
        ImGui::Text("mouse:    %.0f, %.0f", io.MousePos.x, io.MousePos.y);
        ImGui::Text("mousedown:%d", io.MouseDown[0] ? 1 : 0);
        ImGui::Text("display:  %.0fx%.0f", io.DisplaySize.x, io.DisplaySize.y);

        wchar_t fgClass[128] = {};
        wchar_t fgTitle[128] = {};
        HWND fg = GetForegroundWindow();
        GetClassNameW(fg, fgClass, 128);
        GetWindowTextW(fg, fgTitle, 128);
        ImGui::Text("fg class: %ls", fgClass);
        ImGui::Text("fg title: %ls", fgTitle);

        ImGui::End();
    }

    if (aim && !menu) {
        const ImVec2 d = ImGui::GetIO().DisplaySize;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 center = ImVec2(d.x * 0.5f, d.y * 0.5f);

        if (aimCfg.showFov) {
            float r = d.y * (aimCfg.fov / 180.0f);
            if (aimCfg.fovFill) {
                dl->AddCircleFilled(center, r, IM_COL32(255, 255, 255, 30));
            }
            dl->AddCircle(center, r, IM_COL32(255, 255, 255, 110), 72, 1.0f);
        }

        if (aimCfg.showDot) {
            dl->AddCircleFilled(center, 2.5f, IM_COL32(255, 255, 255, 200));
        }
    }

    Esp::SetEnabled(esp);
    Esp::Draw();

    bool hold = false;
    if (aimCfg.keyMode == 0) hold = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    else if (aimCfg.keyMode == 1) hold = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    else hold = true;

    if (aim && !menu && hold) {
        AimbotTick();
    }
}

bool GuiIsMenuOpen() {
    return menu;
}
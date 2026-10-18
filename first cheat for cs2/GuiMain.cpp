#include "GuiMain.h"
#include "esp.h"
#include "imgui/imgui.h"
#include <windows.h>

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

        ImGui::Separator();
        Esp::Status st = Esp::GetStatus();
        ImGui::Text("attached: %s", st.attached ? "yes" : "no");
        ImGui::Text("client:   0x%llX", (unsigned long long)st.clientBase);
        ImGui::Text("entities: 0x%llX", (unsigned long long)st.entityList);
        ImGui::Text("players:  %d", st.players);
        ImGui::Text("viewmat:  %s", st.viewMatrixOk ? "ok" : "zero");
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

    Esp::SetEnabled(esp);
    Esp::Draw();
}

bool GuiIsMenuOpen() {
    return menu;
}
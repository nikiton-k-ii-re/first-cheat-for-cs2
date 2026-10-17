#include "GuiMain.h"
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

        ImGui::End();
    }
}

bool GuiIsMenuOpen() {
    return menu;
}

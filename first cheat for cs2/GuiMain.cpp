#include "GuiMain.h"
#include "imgui/imgui.h"
#include <windows.h>




void GuiMainDraw(){
	
	
	static bool menu = false;
	static bool esp = false;
	static bool aim = false;
	
	if (GetAsyncKeyState(VK_INSERT) & 1) {
		menu = !menu;
	}
	if (menu) {
		ImGui::Begin("n1kitoncheatcs2");
		ImGui::Checkbox("Esp", &esp);
		ImGui::Checkbox("Aim", &aim);
		ImGui::End();
		// улучшим тут менюшку
	}
}

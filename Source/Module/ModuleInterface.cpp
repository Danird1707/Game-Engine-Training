#include "Globals.h"
#include "ModuleInterface.h"
#include "ImGuiPass.h"
#include "D3D12Module.h"

ModuleInterface::ModuleInterface() {

}

ModuleInterface::ModuleInterface(HWND wnd) {

	m_wnd = wnd;
}

bool ModuleInterface::init() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	m_ImGuiPass = new ImGuiPass(instance->getDevice().Get(), m_wnd);

	return true;
}

void ModuleInterface::preRender() {

	m_ImGuiPass->startFrame();
}

void ModuleInterface::render() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();

	//ImGui
	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("Window"))
		{
			ImGui::MenuItem("FPS", nullptr, &showInformation);
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}

	if (showInformation)
	{
		ImGui::Begin("FPS");
		ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
		ImGui::End();
	}

	m_ImGuiPass->record(instance->getCommandList());
}


void ModuleInterface::postRender() {


}



bool ModuleInterface::cleanUp() {

	//Shutdown ImGui
	m_ImGuiPass->~ImGuiPass();

	return true;
}
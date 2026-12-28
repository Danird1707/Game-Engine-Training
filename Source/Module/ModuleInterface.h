#pragma once
#include "Module.h"

class ImGuiPass;


//Module used for engine interface
class ModuleInterface : public Module {
public:
	ModuleInterface();
	ModuleInterface(HWND wnd);
	bool init() override;
	bool cleanUp() override;
	void preRender() override;
	void postRender() override;
	void render() override;
private:
	ImGuiPass* m_ImGuiPass;
	HWND m_wnd;
	bool showInformation = false;
};
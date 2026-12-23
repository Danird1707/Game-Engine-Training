#pragma once

#include "Module.h"

#include <dxgi1_6.h>

class ModuleEx1 : public Module {
public:
	ModuleEx1();
	void render() override;
private:
};
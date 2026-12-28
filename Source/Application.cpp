#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"
#include "Module/D3D12Module.h"
#include "Module/ModuleEx1.h"
#include "Module/ModuleEx2.h"
#include "Module/ModuleEx23D.h"
#include "Module/ModuleEx4.h"
#include "Module/ModuleSampler.h"
#include "Module/ModuleResources.h"
#include "Module/ModuleShaderDescriptors.h"
#include "Module/CameraModule.h"
#include "Module/ModuleInterface.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{    
    modules.push_back(new ModuleInput((HWND)hWnd));
    modules.push_back(d3d12 = new ModuleD3D12((HWND)hWnd));
    modules.push_back(camera = new CameraModule());
    //modules.push_back(new ModuleEx1());
    //modules.push_back(new ModuleEx2((HWND)hWnd));
    //modules.push_back(new ModuleEx23D((HWND)hWnd));
    modules.push_back(resources = new ModuleResources());
    modules.push_back(shaderDescriptors = new ModuleShaderDescriptors());
    modules.push_back(sampler = new ModuleSampler());
    modules.push_back(new ModuleEx4((HWND)hWnd));
    modules.push_back(engineinterface = new ModuleInterface((HWND)hWnd));
}

Application::~Application()
{
    cleanUp();

	for(auto it = modules.rbegin(); it != modules.rend(); ++it)
    {
        delete *it;
    }
}
 
bool Application::init()
{
	bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}

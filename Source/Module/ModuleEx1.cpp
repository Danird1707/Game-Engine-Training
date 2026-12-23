#include "Globals.h"
#include "ModuleEx1.h"
#include "D3D12Module.h"


ModuleEx1::ModuleEx1() {

}


void ModuleEx1::render() {

    ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
    if (!d3d12) return; // Si D3D12 aún no existe, salimos sin crashear

    auto cmdList = d3d12->getCommandList();
    if (!cmdList) return; // Si el command list no está listo, salimos

    auto rtv = d3d12->GetRenderTargetDescriptor();

    // Ejecutamos la limpieza en rojo de forma segura
    Vector4 rgb(1.0f, 0.0f, 0.0f, 1.0f);
    cmdList->ClearRenderTargetView(rtv, &rgb.x, 0, nullptr);
}
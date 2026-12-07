#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleResources.h"
#include "D3D12Module.h"

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetCPUHandle(UINT index) {
		
	D3D12_CPU_DESCRIPTOR_HANDLE handle = srvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>(index) * m_descriptorSize;
	return handle;

}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetGPUHandle(UINT index) {

	D3D12_GPU_DESCRIPTOR_HANDLE handle = srvHeap->GetGPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>(index) * m_descriptorSize;
	return handle;
}



bool ModuleShaderDescriptors::init() {
	
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources resources;
	//Create heap
	m_descriptorSize = instance->getDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	index = 0;
	D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = {};
	srvHeapDesc.NumDescriptors = 64;
	srvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	srvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	if (FAILED(instance->getDevice()->CreateDescriptorHeap(&srvHeapDesc, IID_PPV_ARGS(&srvHeap))))
	{
		LOG("Failed to create SRV heap");
		return false;
	}
	return true;
}

bool ModuleShaderDescriptors::createSRV(ComPtr<ID3D12Resource> texture) {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources resources;
	AllocateDescriptor();

	//Create shader resource view
	instance->getDevice().Get()->CreateShaderResourceView(texture.Get(), nullptr, nextFreeSlot);
	

	return true;
}

void ModuleShaderDescriptors::AllocateDescriptor() {

	nextFreeSlot = GetCPUHandle(index);
	index += 1;
}

void ModuleShaderDescriptors::reset() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	instance->Flush();
	nextFreeSlot = srvHeap->GetCPUDescriptorHandleForHeapStart();
	index = 0;
}


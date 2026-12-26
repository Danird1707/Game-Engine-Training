#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleResources.h"
#include "D3D12Module.h"


UINT ModuleShaderDescriptors::createNullTexture2DSRV()
{
	ModuleD3D12* instance = ModuleD3D12::GetInstance();

	UINT descriptorIndex = index;
	D3D12_CPU_DESCRIPTOR_HANDLE nextFreeSlot = GetCPUHandle(index);
	index += 1;

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Shader4ComponentMapping =
		D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

	srvDesc.Texture2D.MostDetailedMip = 0;
	srvDesc.Texture2D.MipLevels = 1;
	srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

	instance->getDevice()->CreateShaderResourceView(
		nullptr, &srvDesc, nextFreeSlot);

	return descriptorIndex;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetCPUHandle(UINT index) const{
		
	D3D12_CPU_DESCRIPTOR_HANDLE handle = srvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>(index) * m_descriptorSize;
	return handle;

}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::GetGPUHandle(UINT index) const{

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

bool ModuleShaderDescriptors::createSRV(ID3D12Resource* texture) {

	if (!texture) {
		LOG("No texture found");
		return false;
	}
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources resources;
	D3D12_CPU_DESCRIPTOR_HANDLE nextFreeSlot = GetCPUHandle(index);
	index += 1;

	//Create shader resource view
	instance->getDevice().Get()->CreateShaderResourceView(texture, nullptr, nextFreeSlot);
	

	return true;
}


void ModuleShaderDescriptors::reset() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	instance->Flush();
	index = 0;
}


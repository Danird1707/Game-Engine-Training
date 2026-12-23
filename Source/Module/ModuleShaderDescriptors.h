#pragma once
#include <filesystem>
#include "Module.h"

#include <dxgi1_6.h>

class ModuleShaderDescriptors : public Module {
public:
	bool init() override;
	bool createSRV(ComPtr<ID3D12Resource> texture);
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(UINT index);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT index); 
	UINT getCurrentIndex() { return index; }
	void reset();
	void AllocateDescriptor();
	ComPtr<ID3D12DescriptorHeap> getHeap() { return srvHeap; }
	UINT createNullTexture2DSRV();

private:
	ComPtr<ID3D12DescriptorHeap> srvHeap;
	UINT index;
	UINT m_descriptorSize = 0;
	D3D12_CPU_DESCRIPTOR_HANDLE nextFreeSlot;
};
#pragma once
#include <filesystem>
#include "Module.h"

#include <dxgi1_6.h>

class ModuleShaderDescriptors : public Module {
public:
	bool init() override;
	bool createSRV(ID3D12Resource* texture);
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(UINT index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT index) const; 
	UINT getCurrentIndex() { return index; }
	void reset();
	ComPtr<ID3D12DescriptorHeap> getHeap() { return srvHeap; }
	UINT createNullTexture2DSRV();

private:
	ComPtr<ID3D12DescriptorHeap> srvHeap;
	UINT index;
	UINT m_descriptorSize = 0;

};
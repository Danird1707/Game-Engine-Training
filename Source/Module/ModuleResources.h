#pragma once
#include "Module.h"

#include <dxgi1_6.h>


class ModuleResources : public Module {

public:
	ComPtr<ID3D12Resource> CreateDefaultBuffer(const void* initData, UINT64 byteSize);
	ComPtr<ID3D12Resource> CreateDepthBuffer();
private:
	ComPtr<ID3D12PipelineState> pso;
};
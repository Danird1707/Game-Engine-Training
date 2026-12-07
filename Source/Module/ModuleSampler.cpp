#include "Globals.h"
#include "ModuleSampler.h"

void ModuleSampler::CreateDefaultSamplers(ID3D12Device* device) {
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplerHeap->GetCPUDescriptorHandleForHeapStart();
	D3D12_SAMPLER_DESC samplers[] = {
	{ // 1. Linear wrap
	D3D12_FILTER_MIN_MAG_MIP_LINEAR ,
	D3D12_TEXTURE_ADDRESS_MODE_WRAP , D3D12_TEXTURE_ADDRESS_MODE_WRAP , D3D12_TEXTURE_ADDRESS_MODE_WRAP ,
	0.0f, // MipLODBias
	1, // MaxAnisotropy
	D3D12_COMPARISON_FUNC_NONE , // ignored for non-comparison filters
	{ 0, 0, 0, 0 }, // BorderColor (unused)
	0.0f, D3D12_FLOAT32_MAX // MinLOD, MaxLOD
	},
		// 2. Point clamp ...
	};
	for (size_t i = 0; i < std::size(samplers); ++i) {
		device->CreateSampler(&samplers[i], cpuHandle);
		cpuHandle.ptr += samplerDescriptorSize; // next slot
	}
}
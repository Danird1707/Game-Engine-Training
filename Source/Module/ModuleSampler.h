#pragma once

#include "Module.h"
#include "D3D12Module.h"

class ModuleSampler : public Module {
public:
	bool init() override{
		ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
		ID3D12Device* device = d3d12->getDevice().Get();
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
		heapDesc.NumDescriptors = 1;
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap));
		samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
		CreateDefaultSamplers(device); // e.g. linear wrap, point clamp
		return true;
	}
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(int index) {
		return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
	}
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(int index) {
		return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
	}
	void CreateDefaultSamplers(ID3D12Device* device);
	ComPtr <ID3D12DescriptorHeap > getHeap() { return samplerHeap; }

private:
	ComPtr <ID3D12DescriptorHeap > samplerHeap;
	UINT samplerDescriptorSize = 0;
};
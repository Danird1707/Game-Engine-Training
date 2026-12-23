#pragma once

#include "Module.h"

#include <dxgi1_6.h>


#define BUFFERCOUNT 2

class ImGuiPass;

class ModuleD3D12 : public Module
{
public:
	ModuleD3D12();
	ModuleD3D12(HWND wnd);

	bool init() override;
	bool cleanUp() override;
	void preRender() override;
	void postRender() override;
	void render() override;
	void update() override;

	ComPtr<ID3D12CommandAllocator> GetAllocator() { return allocator[currentBackBufferIdx].Get(); }
	ComPtr<ID3D12CommandQueue> GetQueue() { return queue; }
	D3D12_CPU_DESCRIPTOR_HANDLE getRenderTargetDescriptor();
	ID3D12Resource* getBackBuffer() { return backBuffers[currentBackBufferIdx].Get(); }
	ID3D12GraphicsCommandList4* getCommandList() { return list.Get(); }
	static ModuleD3D12* GetInstance() { return s_instance; }
	D3D12_CPU_DESCRIPTOR_HANDLE GetRenderTargetDescriptor() { return rtv; }
	ComPtr<ID3D12Device5> getDevice() { return device; }
	void Flush();
	long getBackBufferWidth() { return backbufferSize[0]; }
	long getBackBufferHeight() { return backbufferSize[1]; }
	bool resetCommandList(ComPtr<ID3D12PipelineState> pso);
	void resize();

private:
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12Device5> device;
	ComPtr<IDXGIFactory6> factory;
	ComPtr<ID3D12Fence> fence;
	ComPtr<ID3D12CommandAllocator> allocator[BUFFERCOUNT];
	ComPtr<ID3D12GraphicsCommandList4> list;
	ComPtr<ID3D12CommandQueue> queue;
	HWND wnd;
	ComPtr<ID3D12DescriptorHeap> heap;
	ComPtr<ID3D12Resource> backBuffers[BUFFERCOUNT];
	unsigned FenceCounter = 0;
	HANDLE event = NULL;
	ComPtr<IDXGISwapChain4> swapChain;
	unsigned currentBackBufferIdx = 0;
	unsigned FenceValues[BUFFERCOUNT] = { 0, 0 };
	bool allowTearing = false;
	bool vsync = true;
	ImGuiPass* m_ImGuiPass;
	D3D12_CPU_DESCRIPTOR_HANDLE rtv;
	static ModuleD3D12* s_instance;
	CD3DX12_RESOURCE_BARRIER barrier;
	long backbufferSize[2] = { 0,0 };
	D3D12_DESCRIPTOR_HEAP_DESC heapdesc = {};
	bool showInformation = false;
};
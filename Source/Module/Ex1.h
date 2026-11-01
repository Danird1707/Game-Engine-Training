#pragma once

#include "Module.h";

#include <dxgi1_6.h>

class ModuleEx1 :public Module {
public:
	bool init() override;
	void preRender() override;
	void postRender() override;
	void render() override;
private:
	ComPtr<ID3D12CommandList> list;
	ComPtr<ID3D12CommandAllocator> allocator;
	ComPtr<ID3D12CommandQueue> queue;
};
#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "ModuleSampler.h"

class ModuleEx4 : public Module {
public:
	ModuleEx4(HWND wnd);
	bool init() override;
	void render() override;
	bool cleanUp() override;
	bool RootSignature();
	void resizeDepthBuffer();

private:
	ComPtr<ID3D12Resource> VertexBuffer;
	ComPtr<ID3D12Resource> DepthBuffer;
	ComPtr<ID3D12PipelineState> pso;
	ComPtr<ID3D12RootSignature> rootSignature;
	D3D12_VERTEX_BUFFER_VIEW vbv = {};
	HWND m_wnd;
	Matrix model;
	Matrix view;
	Matrix proj;
	DebugDrawPass* debugDraw;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	ComPtr<ID3D12Resource> textureDog;
	D3D12_GPU_DESCRIPTOR_HANDLE dogHandle;
	UINT depthWidth = 0;
	UINT depthHeight = 0;
	bool showgrid = true;
	bool showaxis = true;
};
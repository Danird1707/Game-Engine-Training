#pragma once

#include "Module.h"
#include "DebugDrawPass.h"


class ModuleEx23D : public Module {
public:
	ModuleEx23D(HWND wnd);
	bool init() override;
	void render() override;
	bool RootSignature();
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
};
#pragma once

#include "Module.h"

#include <dxgi1_6.h>

class ModuleEx2 : public Module {

public:
	ModuleEx2(HWND wnd);
	bool init() override;
	void render() override;
	bool EmptyRootSignature();

private:
	ComPtr<ID3D12Resource> VertexBuffer;
	ComPtr<ID3D12PipelineState> pso;
	ComPtr<ID3D12RootSignature> rootSignature;
	D3D12_VERTEX_BUFFER_VIEW vbv = {};
	HWND m_wnd;
};

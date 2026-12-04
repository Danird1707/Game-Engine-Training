#include "Globals.h"
#include "ModuleEx2.h"
#include "D3D12Module.h"
#include "Vertex.h"
#include "ModuleResources.h"
#include "ReadData.h"

ModuleEx2::ModuleEx2(HWND wnd) {
	m_wnd = wnd;
}
bool ModuleEx2::EmptyRootSignature() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
	rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
		return false;
	
	if (FAILED(instance->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
		return false;

	return true;
}


bool ModuleEx2::init() {


	
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources resources;
	Vertex vertex;
	VertexBuffer = resources.CreateDefaultBuffer(vertices, sizeof(vertices));


	//Create vertex buffer view
	vbv.BufferLocation = VertexBuffer->GetGPUVirtualAddress();
	vbv.SizeInBytes = static_cast<UINT>(sizeof(vertices));
	vbv.StrideInBytes = static_cast<UINT>(sizeof(Vertex));

	//Create PSO
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	if (!EmptyRootSignature()) 
	{
		LOG("Failed to create signature");
		return false; 
	}

	psoDesc.pRootSignature = rootSignature.Get();
	auto dataVS = DX::ReadData(L"Exercise2VS.cso");
	auto dataPS = DX::ReadData(L"Exercise2PS.cso");
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };

	D3D12_INPUT_ELEMENT_DESC layout[] = { { "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };

	psoDesc.InputLayout = { layout, sizeof(layout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1, 0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

	bool ok = SUCCEEDED(instance->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
	return ok;

}

void ModuleEx2::render() {

	ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
	if (!d3d12) return; // Si D3D12 aún no existe, salimos sin crashear

	auto cmdList = d3d12->getCommandList();
	if (!cmdList) return; // Si el command list no está listo, salimos

	auto rtv = d3d12->GetRenderTargetDescriptor();

	//Draw triangle
	bool ok = d3d12->resetCommandList(pso.Get());

	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	cmdList->ResourceBarrier(1, &barrier);

	rtv = d3d12->getRenderTargetDescriptor();
	// Ejecutamos la limpieza en rojo de forma segura
	Vector4 rgb(0.0f, 0.0f, 0.0f, 1.0f);
	cmdList->ClearRenderTargetView(rtv, &rgb.x, 0, nullptr);
	cmdList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

	cmdList->SetGraphicsRootSignature(rootSignature.Get());
	cmdList->IASetVertexBuffers(0, 1, &vbv);

	RECT winSize;
	if (!GetWindowRect(m_wnd, &winSize)) { LOG("Failed to get windows size"); }
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	float width = float(d3d12->getBackBufferWidth());
	float height = float(d3d12->getBackBufferHeight());
	D3D12_VIEWPORT viewport{ 0.0, 0.0, width, height , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, width, height };
	
	cmdList->RSSetViewports(1, &viewport);
	cmdList->RSSetScissorRects(1, &scissor);
	cmdList->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	cmdList->DrawInstanced(3,1,0,0);
	HRESULT hr;
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	cmdList->ResourceBarrier(1, &barrier);
	hr = cmdList->Close();

	if (FAILED(hr)) {

		LOG("Failed to close Commandlist");
	}
}
#include "Globals.h"
#include "ModuleEx4.h"
#include "D3D12Module.h"
#include "QuadVertex.h"
#include "ModuleResources.h"
#include "ReadData.h"


ModuleEx4::ModuleEx4(HWND wnd) {
	m_wnd = wnd;
}

bool ModuleEx4::RootSignature() {

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	CD3DX12_ROOT_PARAMETER rootParameters;
	rootParameters.InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0); // number of 32 bit elements in a matrix
	rootSignatureDesc.Init(1, &rootParameters, 0, nullptr,
		D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
	ComPtr<ID3DBlob> rootSignatureBlob;

	// TODO: Root Signature Creation From previous lecture
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rootSignatureBlob, nullptr)))
		return false;

	if (FAILED(instance->getDevice()->CreateRootSignature(0, rootSignatureBlob->GetBufferPointer(), rootSignatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
		return false;

	return true;
}


bool ModuleEx4::init() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources resources;
	Vertex vertex;
	VertexBuffer = resources.CreateDefaultBuffer(vertices, sizeof(vertices));

	//Create Matrices
	model = Matrix::Identity;
	view = Matrix::CreateLookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero, Vector3::Up);
	float aspect = float(instance->getBackBufferWidth()) / float(instance->getBackBufferHeight());
	float fov = XM_PIDIV4; // PI/4
	proj = Matrix::CreatePerspectiveFieldOfView(fov, aspect, 0.1f, 1000.0f);


	//Create vertex buffer view
	vbv.BufferLocation = VertexBuffer->GetGPUVirtualAddress();
	vbv.SizeInBytes = static_cast<UINT>(sizeof(vertices));
	vbv.StrideInBytes = static_cast<UINT>(sizeof(Vertex));

	//Create PSO
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	if (!RootSignature())
	{
		LOG("Failed to create signature");
		return false;
	}

	psoDesc.pRootSignature = rootSignature.Get();
	auto dataVS = DX::ReadData(L"Exercise23DVS.cso");
	auto dataPS = DX::ReadData(L"Exercise2PS.cso");
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };

	D3D12_INPUT_ELEMENT_DESC layout[] = {{ "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 }};

	psoDesc.InputLayout = { layout, sizeof(layout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1, 0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	bool ok = SUCCEEDED(instance->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));

	//Inicialize depthbuffer
	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
	dsvHeapDesc.NumDescriptors = 1;
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

	if (FAILED(instance->getDevice()->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap))))
	{
		LOG("Failed to create DSV heap");
		return false;
	}
	DepthBuffer = resources.CreateDepthBuffer();
	dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
	instance->getDevice()->CreateDepthStencilView(DepthBuffer.Get(), nullptr, dsvHandle);
	debugDraw = new DebugDrawPass(instance->getDevice().Get(), instance->GetQueue().Get());
	return ok;

}

void ModuleEx4::render() {

	ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
	if (!d3d12) return; 

	auto cmdList = d3d12->getCommandList();
	if (!cmdList) return; 

	auto rtv = d3d12->GetRenderTargetDescriptor();

	//Draw square
	bool ok = d3d12->resetCommandList(pso.Get());

	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	cmdList->ResourceBarrier(1, &barrier);

	rtv = d3d12->getRenderTargetDescriptor();
	// Ejecutamos la limpieza en rojo de forma segura
	Vector4 rgb(0.0f, 0.0f, 0.0f, 1.0f);
	cmdList->ClearRenderTargetView(rtv, &rgb.x, 0, nullptr);
	cmdList->OMSetRenderTargets(1, &rtv, FALSE, &dsvHandle);
	cmdList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	cmdList->SetGraphicsRootSignature(rootSignature.Get());
	cmdList->IASetVertexBuffers(0, 1, &vbv);

	//Assign MVP matrix to command list
	Matrix mvp = (model * view * proj).Transpose();
	cmdList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	RECT winSize;
	if (!GetWindowRect(m_wnd, &winSize)) { LOG("Failed to get windows size"); }
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	float width = float(d3d12->getBackBufferWidth());
	float height = float(d3d12->getBackBufferHeight());
	D3D12_VIEWPORT viewport{ 0.0, 0.0, width, height , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, width, height };
	//Debug draw


	//Set viewport
	cmdList->RSSetViewports(1, &viewport);
	cmdList->RSSetScissorRects(1, &scissor);
	cmdList->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	cmdList->DrawInstanced(6, 1, 0, 0);
	dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray); // Grid plane
	dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f); // XYZ axis
	debugDraw->record(d3d12->getCommandList(), width, height, view, proj);
	HRESULT hr;
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	cmdList->ResourceBarrier(1, &barrier);
	hr = cmdList->Close();

	if (FAILED(hr)) {

		LOG("Failed to close Commandlist");
	}
}

bool ModuleEx4::cleanUp() {

	delete debugDraw;
	debugDraw = nullptr;

	VertexBuffer.Reset();
	DepthBuffer.Reset();
	dsvHeap.Reset();
	pso.Reset();
	rootSignature.Reset();

	return true;
}
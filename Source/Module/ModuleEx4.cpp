#include "Globals.h"
#include "ModuleEx4.h"
#include "D3D12Module.h"
#include "QuadVertex.h"
#include "ModuleResources.h"
#include "ReadData.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"
#include "Application.h"
#include "CameraModule.h"

ModuleEx4::ModuleEx4(HWND wnd) {
	m_wnd = wnd;
}

bool ModuleEx4::RootSignature() {

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	CD3DX12_ROOT_PARAMETER rootParameters[2];
	CD3DX12_DESCRIPTOR_RANGE tableRange;
	tableRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0); // 1 SRV at t0, space 0
	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX); // mvp
	rootParameters[1].InitAsDescriptorTable(1, &tableRange, D3D12_SHADER_VISIBILITY_PIXEL); // texture table

	ComPtr<ID3DBlob> rootSignatureBlob;

	//Create static sampler
	CD3DX12_STATIC_SAMPLER_DESC linearWrapSampler;
	linearWrapSampler.Init(0, // shader register s0
		D3D12_FILTER_MIN_MAG_MIP_LINEAR, // linear filtering
		D3D12_TEXTURE_ADDRESS_MODE_WRAP, // U
		D3D12_TEXTURE_ADDRESS_MODE_WRAP, // V
		D3D12_TEXTURE_ADDRESS_MODE_WRAP); // W
	rootSignatureDesc.Init(2, rootParameters, 1, &linearWrapSampler,
		D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	// TODO: Root Signature Creation From previous lecture
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rootSignatureBlob, nullptr)))
		return false;

	if (FAILED(instance->getDevice()->CreateRootSignature(0, rootSignatureBlob->GetBufferPointer(), rootSignatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
		return false;

	return true;
}

void ModuleEx4::resizeDepthBuffer()
{
	ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
	if (!d3d12 || !dsvHeap)
		return;

	const UINT width = static_cast<UINT>(d3d12->getBackBufferWidth());
	const UINT height = static_cast<UINT>(d3d12->getBackBufferHeight());

	if (width == 0 || height == 0 ||
		(width == depthWidth && height == depthHeight))
		return;

	DepthBuffer.Reset();
	DepthBuffer = app->getResources()->CreateDepthBuffer();

	if (!DepthBuffer)
	{
		LOG("Failed to recreate depth buffer");
		return;
	}

	dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
	d3d12->getDevice()->CreateDepthStencilView(
		DepthBuffer.Get(), nullptr, dsvHandle);

	depthWidth = width;
	depthHeight = height;
}

bool ModuleEx4::init() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	ModuleResources* resources = app->getResources();
	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	CameraModule* camera = app->getCamera();
	Vertex vertex;
	VertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));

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
	auto dataVS = DX::ReadData(L"Exercise4VS.cso");
	auto dataPS = DX::ReadData(L"Exercise4PS.cso");
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };

	D3D12_INPUT_ELEMENT_DESC layout[] = {{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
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
	DepthBuffer = resources->CreateDepthBuffer();
	depthWidth = static_cast<UINT>(instance->getBackBufferWidth());
	depthHeight = static_cast<UINT>(instance->getBackBufferHeight());

	dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
	instance->getDevice()->CreateDepthStencilView(DepthBuffer.Get(), nullptr, dsvHandle);
	debugDraw = new DebugDrawPass(instance->getDevice().Get(), instance->GetQueue().Get());

	//Upload textures
	textureDog = resources->createTextureFromFile(std::wstring(L"assets/resource_files/dog.dds"));
	UINT srvIndex = descriptors->getCurrentIndex();
	ok = descriptors->createSRV(textureDog);
	if (!ok) { LOG("Failed to create SRV"); }

	dogHandle = descriptors->GetGPUHandle(srvIndex);

	return ok;

}

void ModuleEx4::render() {

	ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
	if (!d3d12) return; 
	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	ModuleSampler* samplers = app->getSamplers();

	auto cmdList = d3d12->getCommandList();
	if (!cmdList) return; 

	auto rtv = d3d12->GetRenderTargetDescriptor();

	rtv = d3d12->getRenderTargetDescriptor();
	
	resizeDepthBuffer();
	Vector4 rgb(0.0f, 0.0f, 0.0f, 1.0f);
	cmdList->SetPipelineState(pso.Get());
	cmdList->ClearRenderTargetView(rtv, &rgb.x, 0, nullptr);
	cmdList->OMSetRenderTargets(1, &rtv, FALSE, &dsvHandle);
	cmdList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	cmdList->SetGraphicsRootSignature(rootSignature.Get());
	cmdList->IASetVertexBuffers(0, 1, &vbv);


	//Assign MVP matrix to command list
	CameraModule* camera = app->getCamera();
	Matrix camView = camera->getViewMatrix();
	Matrix camProj = camera->getProjectionMatrix();

	Matrix mvp = (model * camView * camProj).Transpose();
	RECT winSize;
	if (!GetClientRect(m_wnd, &winSize)) { LOG("Failed to get windows size"); }
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	float width = float(d3d12->getBackBufferWidth());
	float height = float(d3d12->getBackBufferHeight());
	D3D12_VIEWPORT viewport{ 0.0, 0.0, width, height , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, width, height };
	
	//Bind the shader-visible heaps
	ID3D12DescriptorHeap* descriptorHeaps[] = { descriptors->getHeap().Get(), samplers->getHeap().Get()};
	cmdList->SetDescriptorHeaps(UINT(std::size(descriptorHeaps)), descriptorHeaps);
	cmdList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	cmdList->SetGraphicsRootDescriptorTable(1, dogHandle);
	//cmdList->SetGraphicsRootDescriptorTable(2, samplers->GetGPUHandle(ModuleSampler::Type(sampler)));

	//Set viewport
	cmdList->RSSetViewports(1, &viewport);
	cmdList->RSSetScissorRects(1, &scissor);
	cmdList->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	cmdList->DrawInstanced(6, 1, 0, 0);
	if (showgrid)
		dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);

	if (showaxis)
		dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
	debugDraw->record(d3d12->getCommandList(), width, height, camView, camProj);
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
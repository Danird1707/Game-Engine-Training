#include "Globals.h"
#include "D3D12Module.h"
#include "ImGuiPass.h"



ModuleD3D12* ModuleD3D12::s_instance = nullptr;

ModuleD3D12::ModuleD3D12() {

}

ModuleD3D12::ModuleD3D12(HWND hwnd) {
	wnd = hwnd;
	s_instance = this;
}

void ModuleD3D12::Flush() {
	queue->Signal(fence.Get(), ++FenceCounter);
	fence->SetEventOnCompletion(FenceCounter, event);
	WaitForSingleObject(event, INFINITE);
}


bool ModuleD3D12::resetCommandList(ComPtr<ID3D12PipelineState> pso) {

	HRESULT hr;

	hr = list->Reset(allocator[currentBackBufferIdx].Get(), pso.Get());

	if (FAILED(hr)) {

		LOG("Failed to reset command list");
		return false;
	}
	return true;
}



bool ModuleD3D12::init() {
	HRESULT hr;
	s_instance = this;

	#if defined(_DEBUG)
		ComPtr<ID3D12Debug> debugInterface;
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface)))) {
			debugInterface->EnableDebugLayer();
		}
		else {
			LOG("Failed to obtain DebugInterface");
			return false;
		}

	#endif

	#if defined(_DEBUG)
			if (FAILED(CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&factory)))) {
				LOG("Failed to create DXGIFactory2");
				return false;
			}
	#else
			if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))) {
				LOG("Failed to create DXGIFactory2");
				return false;
			}
	#endif


	if (SUCCEEDED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)))) {
		hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));
		if (FAILED(hr)) return false;
	}
		else return false;
	

	#if defined(_DEBUG)
		ComPtr<ID3D12InfoQueue> infoQueue;
		device.As(&infoQueue);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
	#endif

	///////////////////////////////////////////////////
	

	m_ImGuiPass = new ImGuiPass(device.Get(), wnd);
	
	//Create allocator
		for (int i = 0; i < BUFFERCOUNT; ++i) {
			hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator), &allocator[i]);
			if (FAILED(hr)) return false;
		}

	//Create command list
		hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator[0].Get(), nullptr, IID_PPV_ARGS(&list));
		if (FAILED(hr)) return false;
		hr = list->Close();
		if (FAILED(hr)) return false;
	
	//Create command queue
		D3D12_COMMAND_QUEUE_DESC queueDesc = {};
		queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
		queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;

		hr = device->CreateCommandQueue(&queueDesc, __uuidof(ID3D12CommandQueue), &queue);

	//Create swap-chain
		RECT winSize;
		
		if (!GetClientRect(wnd, &winSize)) { return false; }
		backbufferSize[0] = { winSize.right - winSize.left };
		backbufferSize[1] = { winSize.bottom - winSize.top };
		DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
		swapChainDesc.Width = winSize.right - winSize.left;
		swapChainDesc.Height = winSize.bottom - winSize.top ;
		swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; 
		swapChainDesc.Stereo = FALSE; 
		swapChainDesc.SampleDesc = { 1, 0 }; 
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; 
		swapChainDesc.BufferCount = BUFFERCOUNT; 
		swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; 
		swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED; 
		swapChainDesc.Flags = 0;
		ComPtr<IDXGISwapChain1> swapChain1;
		hr = factory->CreateSwapChainForHwnd(queue.Get(), wnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
		if (FAILED(hr)) {
			LOG("Failed to create swap-chain for hwnd");
			return false;
		}
		hr = swapChain1.As(&swapChain);
		if (FAILED(hr)) {
			LOG("Failed to convert swapchain");
			return false;
		}
		

		//Create Despcriptor heap
		heapdesc.NumDescriptors = 2;
		heapdesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;

		hr = device->CreateDescriptorHeap(&heapdesc, IID_PPV_ARGS(&heap));
		UINT rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

		
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle(heap->GetCPUDescriptorHandleForHeapStart());
		
		for (int i = 0; i < 2; i++) {
			hr = swapChain1->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));
			device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
			rtvHandle.ptr += rtvDescriptorSize;
		}
		
		//Create fence
		hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), &fence);
		if (FAILED(hr)) {
			LOG("Failed to create fence");
			return false;
		}
		else {
			event = CreateEvent(NULL, FALSE, FALSE, NULL);
			if (event == NULL) return false;
		}

		return true;

}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getRenderTargetDescriptor()
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), currentBackBufferIdx, device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
}



void ModuleD3D12::preRender() 
{
	HRESULT hr;
	bool show_demo_window = true;
	currentBackBufferIdx = swapChain->GetCurrentBackBufferIndex();
	if (fence->GetCompletedValue() < FenceValues[currentBackBufferIdx]) {
		hr = fence->SetEventOnCompletion(FenceValues[currentBackBufferIdx], event);
		if (FAILED(hr)) {

			LOG("Failed to set event on fence");
		}
		DWORD waitResult = WaitForSingleObject(event, INFINITE);
	}
	hr = allocator[currentBackBufferIdx]->Reset();
	m_ImGuiPass->startFrame();
	if (FAILED(hr)) {

		LOG("Failed to reset allocator");
	}
}

void ModuleD3D12::postRender() 
{	

	//ImGui
	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("Window"))
		{
			ImGui::MenuItem("FPS", nullptr, &showInformation);
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}

	if (showInformation)
	{
		ImGui::Begin("FPS");
		ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
		ImGui::End();
	}

	m_ImGuiPass->record(list.Get());

	//Close command list
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	list->ResourceBarrier(1, &barrier);
	HRESULT hr;
	hr = list->Close();

	if (FAILED(hr)) {

		LOG("Failed to close Commandlist");
	}
	ID3D12CommandList* ppCommandLists[] = { list.Get() };
	queue->ExecuteCommandLists(UINT(std::size(ppCommandLists)), ppCommandLists);
	queue->Signal(fence.Get(), ++FenceCounter);
	FenceValues[currentBackBufferIdx] = FenceCounter;
	UINT syncInterval = vsync ? 1 : 0;
	UINT presentFlags = (!vsync && allowTearing) ? DXGI_PRESENT_ALLOW_TEARING : 0;
	swapChain->Present(syncInterval, presentFlags);

}

void ModuleD3D12::render() 
{	
	
	bool ok = resetCommandList(nullptr);

	barrier = CD3DX12_RESOURCE_BARRIER::Transition(getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	list->ResourceBarrier(1, &barrier);

	//rtv = getRenderTargetDescriptor();
	//Reccord clear render target view
	//Vector4 rgb(0.0f, 0.0f, 0.0f, 1.0f);
	//list->ClearRenderTargetView(rtv, &rgb.x, 0, nullptr);
	//list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
	
	
}

void ModuleD3D12::update() {


}

bool ModuleD3D12::cleanUp()
{

	if (device && queue && fence)
	{
		FenceCounter++;
		HRESULT hr = queue->Signal(fence.Get(), FenceCounter);

		if (fence->GetCompletedValue() < FenceCounter)
		{
			hr = fence->SetEventOnCompletion(FenceCounter, event);
			if (SUCCEEDED(hr)) {
				WaitForSingleObject(event, INFINITE);
			}
		}
	}
	if (event != NULL) {
		CloseHandle(event);
		event = NULL;
	}

	//Shutdown ImGui
	m_ImGuiPass->~ImGuiPass();
	if (s_instance == this) {
		s_instance = nullptr;
	}
	device.Reset();
	adapter.Reset();
	factory.Reset();
	return true;
}

void ModuleD3D12::resize()
{
	if (!swapChain || !device || !wnd || !heap)
		return;

	RECT clientRect = {};
	if (!GetClientRect(wnd, &clientRect))
		return;

	const UINT newWidth =
		static_cast<UINT>(clientRect.right - clientRect.left);
	const UINT newHeight =
		static_cast<UINT>(clientRect.bottom - clientRect.top);

	if (newWidth == 0 || newHeight == 0)
		return;

	if (newWidth == static_cast<UINT>(backbufferSize[0]) &&
		newHeight == static_cast<UINT>(backbufferSize[1]))
		return;

	Flush();

	for (UINT i = 0; i < BUFFERCOUNT; ++i)
	{
		backBuffers[i].Reset();
		FenceValues[i] = 0;
	}

	DXGI_SWAP_CHAIN_DESC desc = {};
	HRESULT hr = swapChain->GetDesc(&desc);
	if (FAILED(hr))
	{
		LOG("Failed to get swap-chain description");
		return;
	}

	hr = swapChain->ResizeBuffers(
		BUFFERCOUNT,
		newWidth,
		newHeight,
		desc.BufferDesc.Format,
		desc.Flags);

	if (FAILED(hr))
	{
		LOG("Failed to resize swap chain");
		return;
	}

	backbufferSize[0] = static_cast<long>(newWidth);
	backbufferSize[1] = static_cast<long>(newHeight);

	const UINT rtvDescriptorSize =
		device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle =
		heap->GetCPUDescriptorHandleForHeapStart();

	for (UINT i = 0; i < BUFFERCOUNT; ++i)
	{
		hr = swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));
		if (FAILED(hr))
		{
			LOG("Failed to get back buffer after resize");
			return;
		}

		device->CreateRenderTargetView(
			backBuffers[i].Get(),
			nullptr,
			rtvHandle);

		rtvHandle.ptr += rtvDescriptorSize;
	}

	currentBackBufferIdx = swapChain->GetCurrentBackBufferIndex();
	rtv = getRenderTargetDescriptor();
}
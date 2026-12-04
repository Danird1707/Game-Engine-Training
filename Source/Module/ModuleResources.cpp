#include "Globals.h"
#include "ModuleResources.h"
#include "D3D12Module.h"



ComPtr<ID3D12Resource> ModuleResources::CreateDefaultBuffer(const void* initData, UINT64 byteSize) {

	ComPtr<ID3D12Resource> VertexBuffer;
	ComPtr<ID3D12Resource> stagingBuffer;
	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	HRESULT k;
	instance->getCommandList()->Reset(instance->GetAllocator().Get(), nullptr);
	// 1. Describe the buffer
	auto bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(byteSize);
	// 2. Specify UPLOAD heap properties
	auto defaultHeap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	// 3. Create the resource
	k = instance->GetInstance()->getDevice()->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&VertexBuffer));
	if (FAILED(k)) {
		LOG("CRASH PREVENTION: Failed to create default vertex buffer!");
		return nullptr;
	}
	// --- CREATE THE STAGING BUFFER (UPLOAD HEAP) ---
	auto uploadHeap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
	k = instance->GetInstance()->getDevice()->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer));

	// Map the buffer: get a CPU pointer to its memory
	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0); // We won't read from it, so range is (0,0)
	stagingBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	// Copy our application data into the GPU buffer
	memcpy(pData, initData, byteSize);
	// Unmap the buffer (invalidate the pointer)
	stagingBuffer->Unmap(0, nullptr);

	instance->getCommandList()->CopyResource(VertexBuffer.Get(), stagingBuffer.Get());
	instance->getCommandList()->Close();
	ID3D12CommandList* ppCommandLists[] = { instance->getCommandList() };
	instance->GetQueue()->ExecuteCommandLists(UINT(std::size(ppCommandLists)), ppCommandLists);

	instance->Flush();

	return VertexBuffer;

}

ComPtr<ID3D12Resource> ModuleResources::CreateDepthBuffer() {

	ComPtr<ID3D12Resource> depthStencilBuffer;
	ComPtr<ID3D12Resource> stagingBuffer;
	HRESULT k;
	ModuleD3D12* instance = ModuleD3D12::GetInstance();

	CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, instance->getBackBufferWidth(), instance->getBackBufferHeight(),
		1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
	// arraySize = 1, mipLevels = 1 (0 would allocate a full mip chain)
	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;
	bool ok = SUCCEEDED(instance->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue,
		IID_PPV_ARGS(&depthStencilBuffer)));

	
	return depthStencilBuffer;
}

#include "Globals.h"
#include "ModuleResources.h"
#include "D3D12Module.h"
#include "DirectXTex.h"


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

bool ModuleResources::LoadTextureFromFile(const std::filesystem::path& path, ScratchImage& image) {

	std::wstring ext = path.extension();
	HRESULT hr;
	if (_wcsicmp(ext.c_str(), L".dds") == 0)
		hr = LoadFromDDSFile(path.c_str(), DDS_FLAGS_NONE, nullptr, image);
	else if (_wcsicmp(ext.c_str(), L".tga") == 0)
		hr = LoadFromTGAFile(path.c_str(), nullptr, image);
	else
		hr = LoadFromWICFile(path.c_str(), WIC_FLAGS_NONE, nullptr,
			image);
	if (FAILED(hr)) return false;

	if (image.GetMetadata().mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
	{
		DirectX::ScratchImage mipChain;
		if (SUCCEEDED(DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(),
			image.GetMetadata(), DirectX::TEX_FILTER_DEFAULT, 0, mipChain)))
			image = std::move(mipChain);
	}
	
	return true;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::filesystem::path& path) {

	//Loads texture from file and its minmaps
	ModuleD3D12* d3d12 = ModuleD3D12::GetInstance();
	bool ok;
	ScratchImage image;
	ok = LoadTextureFromFile(path, image);
	if (!ok) {
		LOG("Failed to load texture from file");
	}

	//Create texture resource
	ComPtr<ID3D12Resource> texture;
	ID3D12Resource* texturePtr = nullptr;
	ok = SUCCEEDED(CreateTexture(d3d12->getDevice().Get(), image.GetMetadata(), &texturePtr));
	if (ok)
	{
		texture = texturePtr;
		texturePtr->Release(); // just before this sentence texturePtr has a reference count = 2
	}

	//Create a staging buffer
	UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
	CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
	ComPtr <ID3D12Resource > stagingBuffer;
	d3d12->getDevice()->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer));

	// Open command list and transition texture to copy destination
	d3d12->GetAllocator()->Reset();
	d3d12->getCommandList()->Reset(d3d12->GetAllocator().Get(), nullptr);

	//Record the copy
	ComPtr<ID3D12Resource> VertexBuffer;
	std::vector< D3D12_SUBRESOURCE_DATA > subData;
	subData.reserve(image.GetImageCount());
	PrepareUpload(d3d12->getDevice().Get(), image.GetImages(), image.GetImageCount(), image.GetMetadata(), subData);
	UpdateSubresources(d3d12->getCommandList(), texture.Get(), stagingBuffer.Get(), 0, 0, INT(image.GetImageCount()), subData.data());

	//Resource barrier
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	d3d12->getCommandList()->ResourceBarrier(1, &barrier);
	d3d12->getCommandList()->Close();

	ID3D12CommandList* commandLists[] = { d3d12->getCommandList() };
	d3d12->GetQueue().Get()->ExecuteCommandLists(std::size(commandLists), commandLists);
	d3d12->Flush();

	return texture;
}

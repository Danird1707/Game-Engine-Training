#pragma once
#include <filesystem>
#include "Module.h"

#include <dxgi1_6.h>

namespace DirectX { class ScratchImage;  struct TexMetadata; }

class ModuleResources : public Module {

public:
	ComPtr<ID3D12Resource> CreateDefaultBuffer(const void* initData, UINT64 byteSize);
	ComPtr<ID3D12Resource> CreateDepthBuffer();
	bool LoadTextureFromFile(const std::filesystem::path &path, ScratchImage& image);
	ComPtr<ID3D12Resource> createTextureFromFile(const std::filesystem::path& path);
private:
	ComPtr<ID3D12PipelineState> pso;

};
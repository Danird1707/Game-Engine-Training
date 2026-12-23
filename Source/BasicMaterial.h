#pragma once


namespace tinygltf {
	struct Material;
	class Model;
	struct PbrMetallicRoughness;
}

class Model;

class BasicMaterial {
public:
	void load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath);
private:
	Vector4 colour;
	ComPtr<ID3D12Resource> colourTex;
};
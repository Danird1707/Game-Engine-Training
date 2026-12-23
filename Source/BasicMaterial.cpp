#include "Globals.h"
#include "BasicMaterial.h"
#include "Application.h"
#include "tiny_gltf.h"
#include "Module/ModuleResources.h"

void BasicMaterial::load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const char* basePath)
{
	ModuleResources* resources = app->getResources();
	colour = Vector4(float(material.baseColorFactor[0]), float(material.baseColorFactor[1]),
		float(material.baseColorFactor[2]), float(material.baseColorFactor[3]));
	if (material.baseColorTexture.index >= 0)
	{
		const tinygltf::Texture& texture = model.textures[material.baseColorTexture.index];
		const tinygltf::Image& image = model.images[texture.source];
		if (!image.uri.empty())
		{
			colourTex = resources->createTextureFromFile(std::string(basePath) + image.uri);
		}
	}
}
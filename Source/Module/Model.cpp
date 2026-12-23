#include "Globals.h"
#include "Model.h"
#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_IMPLEMENTATION /* Only in one of the includes */
#include "tiny_gltf.h"


void Model::load(const char* assetFileName) {

	tinygltf::TinyGLTF gltfContext;
	tinygltf::Model model;
	std::string error, warning;
	// For .glb files, use LoadBinaryFromFile with the same arguments
	bool loadOk = gltfContext.LoadASCIIFromFile(&model, &error, &warning, assetFileName);
	if (!warning.empty()) LOG("Warning loading %s: %s", assetFileName, warning.c_str());
	if (loadOk)
	{
		// Load model implementation
	}
	else LOG("Error loading %s: %s", assetFileName, error.c_str());
}
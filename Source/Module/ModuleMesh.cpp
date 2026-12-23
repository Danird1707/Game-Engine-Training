#include "Globals.h"
#include "ModuleMesh.h"

void Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	auto itPos = primitive.attributes.find("POSITION");
	if (itPos == primitive.attributes.end()) return; // No position, no geometry data
	numVertices = uint32_t(model.accessors[itPos->second].count);
	std::vector<Vertex> vertices(numVertices); // Freed automatically
	uint8_t* vertexData = (uint8_t*)vertices.data(); // Vertex buffer as a byte (uint8_t*) buffer
	bool ok = loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex),
		numVertices, model, itPos->second);
	if (ok) // TEXCOORD_0 is optional: SimpleMath vectors default to zero
		loadAccessorData(vertexData + offsetof(Vertex, texCoord0), sizeof(Vector2), sizeof(Vertex),
			numVertices, model, primitive.attributes, "TEXCOORD_0");
	// ... create the vertex buffer from vertices (see next slides)
}
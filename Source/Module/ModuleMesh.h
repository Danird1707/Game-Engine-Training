#pragma once
#include "Module.h"

namespace tinygltf { class Model;  struct Mesh; struct Primitive; }

class Mesh : public Module {
public:
	struct Vertex
	{
		Vector3 position;
		Vector2 texCoord0;
	};
	void load(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
private:
};
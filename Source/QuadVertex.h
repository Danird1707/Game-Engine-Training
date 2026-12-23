#pragma once
#include "Globals.h"


struct Vertex
{
	Vector3 position;
	Vector2 uv;
};
static Vertex vertices[6] =
{
{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
{ Vector3(-1.0f, 1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
{ Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f, 1.2f) }
};
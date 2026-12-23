#pragma once
#include "Module.h"

#include <dxgi1_6.h>

class CameraModule : public Module {
public:
	CameraModule();
	bool init() override;
	void update() override;
	Matrix getProjectionMatrix() { return proj; }
	Matrix getViewMatrix() { return view; }
	void LookAt(float x, float y, float z);
	void SetFOV(float newFovH);
	void setAspectRatio(float aspect);
	void SetPlaneDistances(float nearDist, float farDist);
	void Position(const Vector3& newPos);
	void Orientation(float pitch, float yaw, float roll);
	void MoveWASD(float elapsedSec);
private:
	Matrix view;
	Matrix proj;
	float fovV;
	float fovH;
	float nearPlane;
	float farPlane;
	Quaternion rotation;
	Vector3 position;
	float aspectRatio;
	UINT64  lastMilis = 0;
	UINT64  elapsedMilis = 0;
};
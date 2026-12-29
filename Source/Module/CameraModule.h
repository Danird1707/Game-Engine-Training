#pragma once
#include "Module.h"

#include <dxgi1_6.h>
#include "Keyboard.h"

class CameraModule : public Module {
public:
	CameraModule();
	bool init() override;
	void update() override;
	Matrix getProjectionMatrix() const { return proj; }
	Matrix getViewMatrix() const { return view; }
	void LookAt(float x, float y, float z);
	void SetFOV(float newFovH);
	void setAspectRatio(float aspect);
	void SetPlaneDistances(float nearDist, float farDist);
	void Position(const Vector3& newPos);
	void Orientation(float pitch, float yaw, float roll);
	void MoveWASD(float elapsedSec);
	void Zoom(float wheelDelta);
	void Focus(const Vector3& target);
	void Orbit();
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
	Vector3 orbitTarget = Vector3::Zero;
	int previousMouseX = 0;
	int previousMouseY = 0;
	bool wasOrbiting = false;
	DirectX::Keyboard::KeyboardStateTracker keyboardTracker;
};
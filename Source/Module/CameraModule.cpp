#include "Globals.h"

#include "CameraModule.h"
#include "D3D12Module.h"
#include "Application.h"
#include "Mouse.h"


CameraModule::CameraModule() {

}


bool CameraModule::init() {

	ModuleD3D12* instance = ModuleD3D12::GetInstance();
	aspectRatio = static_cast<float>(instance->getBackBufferWidth()) / static_cast<float>(instance->getBackBufferHeight());
	position = Vector3(0.0f, 10.0f, 10.0f);
	nearPlane = 0.1f;
	farPlane = 250.0f;
	view = Matrix::CreateLookAt(position, Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f));
	fovH = DirectX::XM_PIDIV4;
	SetFOV(fovH);
	return true;
}


void CameraModule::update() {

	//Move WASD
	float elapsedSec = static_cast<float>(app->getElapsedMilis()) * 0.001f;
	if (elapsedSec <= 0.0f)
	{
		return;
	}
	MoveWASD(elapsedSec);

	//Zoom
	Mouse& mouse = Mouse::Get();
	const Mouse::State mouseState = mouse.GetState();

	if (mouseState.scrollWheelValue != 0)
	{
		float wheelSteps = mouseState.scrollWheelValue / 120.0f;
		Zoom(wheelSteps);

		mouse.ResetScrollWheelValue();
	}

	//Focus camera
	const auto keyState = Keyboard::Get().GetState();
	keyboardTracker.Update(keyState);

	if (keyboardTracker.IsKeyPressed(Keyboard::F))
	{
		Focus(Vector3::Zero); 
	}

	//Orbit
	Orbit();
}


void CameraModule::SetFOV(float newFovH)
{
	if (newFovH <= 0.001f || aspectRatio <= 0.0f)
	{
		return;
	}

	fovH = newFovH;
	fovV = 2.0f * std::atan(std::tan(fovH * 0.5f) / aspectRatio);

	proj = Matrix::CreatePerspectiveFieldOfView(fovV, aspectRatio, nearPlane, farPlane);
}

void CameraModule::setAspectRatio(float aspect) {

	if (aspect <= 0.0f)
	{
		return;
	}
	aspectRatio = aspect;

	fovV = 2.0f * std::atan(std::tan(fovH * 0.5f) / aspectRatio);
	proj = Matrix::CreatePerspectiveFieldOfView(fovV, aspectRatio, nearPlane, farPlane);
	
}

void CameraModule::SetPlaneDistances(float nearDist, float farDist) {

	nearPlane = nearDist;
	farPlane = farDist;
	proj = Matrix::CreatePerspectiveFieldOfView(fovV, aspectRatio, nearPlane, farPlane);
}

void CameraModule::Position(const Vector3& newPos) {

	position = newPos;
	Vector3 forward(-view._13, -view._23, -view._33);
	forward.Normalize();

	view = Matrix::CreateLookAt(position, position + forward, Vector3::Up);
}

void CameraModule::LookAt(float x, float y, float z) {

	Vector3 target(x, y, z);

	view = Matrix::CreateLookAt(position, target, Vector3::Up);
}


void CameraModule::Orientation(float pitch, float yaw, float roll) {

	Matrix rotation = Matrix::CreateFromYawPitchRoll(yaw, pitch, roll);
	Vector3 forward = Vector3::TransformNormal(Vector3(0.0f, 0.0f, -1.0f), rotation);
	Vector3 up = Vector3::TransformNormal(Vector3::Up, rotation);

	forward.Normalize();
	up.Normalize();

	view = Matrix::CreateLookAt(position, position + forward, up);
}

//Method for free move with WASD
void CameraModule::MoveWASD(float elapsedSec) {

	Keyboard& keyboard = Keyboard::Get();
	if (elapsedSec <= 0.0f)
	{
		return;
	}
	const Keyboard::State& keyState = keyboard.GetState();
	Vector3 translate = Vector3::Zero;
	float speed = 5.0f;

	if (keyState.LeftShift || keyState.RightShift) speed *= 2.0f;
	if (keyState.W) translate.z -= speed * elapsedSec;
	if (keyState.S) translate.z += speed * elapsedSec;
	if (keyState.A) translate.x -= speed * elapsedSec;
	if (keyState.D) translate.x += speed * elapsedSec;
	if (keyState.Q) translate.y += speed * elapsedSec;
	if (keyState.E) translate.y -= speed * elapsedSec;

	if (translate.LengthSquared() <= 0.0001f)
	{
		return;
	}

	Vector3 forward(-view._13, -view._23, -view._33);
	if (forward.LengthSquared() <= 0.0001f)
	{
		forward = Vector3(0.0f, 0.0f, -1.0f);
	}
	forward.Normalize();

	Vector3 right = forward.Cross(Vector3::Up);
	if (right.LengthSquared() <= 0.0001f)
	{
		right = Vector3::Right;
	}
	else
	{
		right.Normalize();
	}

	Vector3 up = right.Cross(forward);
	up.Normalize();

	Vector3 worldDelta = (right * translate.x) + (up * translate.y) + (forward * (-translate.z));

	position += worldDelta;
	view = Matrix::CreateLookAt(position, position + forward, up);

}

//Method to zoom with mouse weel
void CameraModule::Zoom(float wheelDelta) {

	Vector3 forward(-view._13, -view._23, -view._33);
	forward.Normalize();

	const float zoomSpeed = 2.0f;

	position += forward * wheelDelta * zoomSpeed;

	view = Matrix::CreateLookAt(position, position + forward, Vector3::Up);
}

//Method for focus the camera on geometry
void CameraModule::Focus(const Vector3& target)
{
	Vector3 forward(-view._13, -view._23, -view._33);
	forward.Normalize();

	const float distance = 10.0f;

	orbitTarget = target;

	position = target + Vector3(0.0f, 10.0f, 10.0f);

	view = Matrix::CreateLookAt(
		position,
		target,
		Vector3::Up
	);
}

//Method to orbit the object
void CameraModule::Orbit()
{
	const auto keys = Keyboard::Get().GetState();
	const auto mouse = Mouse::Get().GetState();

	bool orbiting = (keys.LeftAlt || keys.RightAlt)
		&& mouse.leftButton;

	if (orbiting && wasOrbiting)
	{
		float dx = float(mouse.x - previousMouseX);
		float dy = float(mouse.y - previousMouseY);

		const float sensitivity = 0.003f;

		Vector3 offset = position - orbitTarget;

		Matrix rotation = Matrix::CreateFromYawPitchRoll(
			dx * sensitivity,
			dy * sensitivity,
			0.0f
		);

		offset = Vector3::TransformNormal(offset, rotation);

		position = orbitTarget + offset;

		view = Matrix::CreateLookAt(
			position, orbitTarget, Vector3::Up
		);
	}

	previousMouseX = mouse.x;
	previousMouseY = mouse.y;
	wasOrbiting = orbiting;
}
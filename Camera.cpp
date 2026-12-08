#include "Globals.h"
#include "Camera.h"
#include "Keyboard.h"
#include "Mouse.h"
#include <algorithm>
#include <cmath>

Camera::Camera()
{
    LookAt(Vector3::Zero);
    UpdateProjectionMatrix();
    auto& mouse = Mouse::Get();
    previousScrollWheelValue = mouse.GetState().scrollWheelValue;
}

void Camera::SetFOV(float horizontalFOV)
{
    this->horizontalFOV = horizontalFOV;
    UpdateProjectionMatrix();
}

void Camera::SetAspectRatio(float aspectRatio)
{
    if (aspectRatio <= 0.0f) return;
    if (std::abs(this->aspectRatio - aspectRatio) < 0.0001f) return;
    this->aspectRatio = aspectRatio;
    UpdateProjectionMatrix();
}

void Camera::SetPlaneDistances(float nearPlane, float farPlane)
{
    if (nearPlane <= 0.0f || farPlane <= nearPlane) return;
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
    UpdateProjectionMatrix();
}

void Camera::SetPosition(const Vector3& position)
{
    this->position = position;
}

void Camera::SetFront(const Vector3& front)
{
    this->front = front;
    UpdateBasis();
}

void Camera::SetUp(const Vector3& up)
{
    this->up = up;
    UpdateBasis();
}

void Camera::LookAt(const Vector3& target)
{
    front = target - position;
    front.Normalize();
    UpdateBasis();
}

void Camera::UpdateBasis()
{
    front.Normalize();
    up.Normalize();
    right = front.Cross(up);
    right.Normalize();
    up = right.Cross(front);
    up.Normalize();
}

void Camera::UpdateProjectionMatrix()
{
    const float verticalFOV = 2.0f * std::atan(std::tan(horizontalFOV * 0.5f) / aspectRatio);
    projectionMatrix = Matrix::CreatePerspectiveFieldOfView(verticalFOV,aspectRatio,nearPlane,farPlane);
}

Matrix Camera::GetProjectionMatrix() const
{
    return projectionMatrix;
}

Matrix Camera::GetViewMatrix() const
{
    return Matrix::CreateLookAt(position,position + front,up);
}

void Camera::Focus(const Vector3& target, float boundingRadius)
{
    if (boundingRadius <= 0.0f) return;
    const float verticalFOV = 2.0f * std::atan(std::tan(horizontalFOV * 0.5f) / aspectRatio);
    const float distance = (boundingRadius / std::sin(verticalFOV * 0.5f)) * 1.2f;
    
    // Preserve the current viewing direction.
    front.Normalize();
    position = target - front * distance;
    LookAt(target);
}

void Camera::Update(float deltaTime)
{
    if (deltaTime <= 0.0f) return;
    const auto keyboard = Keyboard::Get().GetState();
    const auto mouse = Mouse::Get().GetState();

    // Mouse wheel zoom.
    const int scrollDelta = mouse.scrollWheelValue - previousScrollWheelValue;
    previousScrollWheelValue = mouse.scrollWheelValue;

    if (scrollDelta != 0)
    {
        const float wheelSteps = static_cast<float>(scrollDelta) / WHEEL_DELTA;
        position += front * wheelSteps * zoomSpeed;
    }

    // Keyboard movement.
    Vector3 movement = Vector3::Zero;
    if (keyboard.IsKeyDown(Keyboard::W)) movement += front;
    if (keyboard.IsKeyDown(Keyboard::S)) movement -= front;
    if (keyboard.IsKeyDown(Keyboard::D)) movement += right;
    if (keyboard.IsKeyDown(Keyboard::A)) movement -= right;
    if (keyboard.IsKeyDown(Keyboard::E)) movement += Vector3::Up;
    if (keyboard.IsKeyDown(Keyboard::Q)) movement -= Vector3::Up;
    if (movement.LengthSquared() > 0.0f)
    {
        movement.Normalize();
        float speed = movementSpeed;
        if (keyboard.IsKeyDown(Keyboard::LeftShift) || keyboard.IsKeyDown(Keyboard::RightShift))
        {
            speed *= fastMovementMultiplier;
        }
        position += movement * speed * deltaTime;
    }
}
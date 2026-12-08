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
    const Vector3 worldUp = Vector3::Up;
    right = front.Cross(worldUp);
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
    orbitTarget = target;
    const float verticalFOV = 2.0f * std::atan(std::tan(horizontalFOV * 0.5f) / aspectRatio);
    const float distance = (boundingRadius / std::sin(verticalFOV * 0.5f)) * 1.2f;
    
    // Preserve the current viewing direction.
    front.Normalize();
    position = target - front * distance;
    LookAt(target);
}

void Camera::Update(float deltaTime)
{
    auto& keyboard = Keyboard::Get();
    auto& mouse = Mouse::Get();
    const auto keyboardState = keyboard.GetState();
    const auto mouseState = mouse.GetState();
    const bool altPressed = keyboardState.LeftAlt || keyboardState.RightAlt;
    const bool orbitInput = altPressed && mouseState.leftButton;

    // ---------------------------------
    // Alt + Left-click: Orbit
    // ---------------------------------

    if (orbitInput)
    {
        isFreeLooking = false;
        if (!isOrbiting)
        {
            Vector3 offset = position - orbitTarget;
            const float radius = offset.Length();
            if (radius > 0.001f)
            {
                orbitYaw = std::atan2(offset.x, offset.z);
                orbitPitch = std::asin( std::clamp(offset.y / radius, -1.0f, 1.0f));
            }
            dragPosX = mouseState.x;
            dragPosY = mouseState.y;
            isOrbiting = true;
        }
        else
        {
            const float deltaX = static_cast<float>(dragPosX - mouseState.x);
            const float deltaY = static_cast<float>(dragPosY - mouseState.y);
            orbitYaw += deltaX * mouseSensitivity;
            orbitPitch += deltaY * mouseSensitivity;
            orbitPitch = std::clamp(orbitPitch,-XM_PIDIV2 + 0.01f,XM_PIDIV2 - 0.01f);
            const float radius = (position - orbitTarget).Length();
            position.x = orbitTarget.x + radius * std::cos(orbitPitch) * std::sin(orbitYaw);
            position.y = orbitTarget.y + radius * std::sin(orbitPitch);
            position.z = orbitTarget.z + radius * std::cos(orbitPitch) * std::cos(orbitYaw);
            front = orbitTarget - position;
            front.Normalize();
            UpdateBasis();
        }
        dragPosX = mouseState.x;
        dragPosY = mouseState.y;
    }
    else
    {
        isOrbiting = false;

        // ---------------------------------
        // Right-click: Free look
        // ---------------------------------

        if (mouseState.rightButton)
        {
            if (!isFreeLooking)
            {
                yaw = std::atan2(front.x, front.z);
                pitch = std::asin( std::clamp(front.y, -1.0f, 1.0f));
                dragPosX = mouseState.x;
                dragPosY = mouseState.y;
                isFreeLooking = true;
            }
            else
            {
                const float deltaX = static_cast<float>(dragPosX - mouseState.x);
                const float deltaY = static_cast<float>(dragPosY - mouseState.y);
                yaw += deltaX * mouseSensitivity;
                pitch += deltaY * mouseSensitivity;
                pitch = std::clamp(pitch,-XM_PIDIV2 + 0.01f,XM_PIDIV2 - 0.01f);
                front.x = std::cos(pitch) * std::sin(yaw);
                front.y = std::sin(pitch);
                front.z = std::cos(pitch) * std::cos(yaw);
                front.Normalize();
                UpdateBasis();
            }
            dragPosX = mouseState.x;
            dragPosY = mouseState.y;
        }
        else
        {
            isFreeLooking = false;
            dragPosX = mouseState.x;
            dragPosY = mouseState.y;
        }
    }

    // ---------------------------------
    // Keyboard movement
    // ---------------------------------

    if (!isOrbiting)
    {
        Vector3 movement = Vector3::Zero;
        if (keyboardState.W) movement += front;
        if (keyboardState.S) movement -= front;
        if (keyboardState.D) movement += right;
        if (keyboardState.A) movement -= right;
        if (keyboardState.E) movement -= Vector3::Up;
        if (keyboardState.Q) movement += Vector3::Up;
        if (movement.LengthSquared() > 0.0f)
        {
            movement.Normalize();
            float speed = movementSpeed;
            if (keyboardState.LeftShift) speed *= fastMovementMultiplier;
            position += movement * speed * deltaTime;
        }
    }

    // ---------------------------------
    // Mouse wheel: Zoom
    // ---------------------------------

    const int currentScrollWheelValue = mouseState.scrollWheelValue;
    const int scrollDelta = currentScrollWheelValue - previousScrollWheelValue;
    if (scrollDelta != 0)
    {
        position += front *(static_cast<float>(scrollDelta) / WHEEL_DELTA) *zoomSpeed;
    }
    previousScrollWheelValue = currentScrollWheelValue;
}
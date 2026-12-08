#pragma once

#include "Globals.h"

class Camera
{
public:
    Camera();

    // Projection settings
    void SetFOV(float horizontalFOV);
    void SetAspectRatio(float aspectRatio);
    void SetPlaneDistances(float nearPlane, float farPlane);

    // Transform
    void SetPosition(const Vector3& position);
    void SetFront(const Vector3& front);
    void SetUp(const Vector3& up);

    void LookAt(const Vector3& target);
    void Focus(const Vector3& target, float boundingRadius);

    // Movement
    void Update(float deltaTime);

    // Matrices
    Matrix GetProjectionMatrix() const;
    Matrix GetViewMatrix() const;

    // Direction vectors
    const Vector3& Position() const { return position; }
    const Vector3& Front() const { return front; }
    const Vector3& Up() const { return up; }
    const Vector3& Right() const { return right; }

private:
    void UpdateBasis();
    void UpdateProjectionMatrix();

    float movementSpeed = 5.0f;
    float fastMovementMultiplier = 3.0f;
    int previousScrollWheelValue = 0;
    float zoomSpeed = 0.5f;
    Vector3 position = Vector3(0.0f, 10.0f, 10.0f);
    Vector3 front = Vector3(0.0f, 0.0f, -1.0f);
    Vector3 up = Vector3::Up;
    Vector3 right = Vector3::Right;
    float horizontalFOV = XM_PIDIV2;
    float aspectRatio = 16.0f / 9.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
    Matrix projectionMatrix = Matrix::Identity;
    bool isFreeLooking = false;
    int dragPosX = 0;
    int dragPosY = 0;
    float mouseSensitivity = 0.005f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    Vector3 orbitTarget = Vector3::Zero;
    bool isOrbiting = false;
    float orbitYaw = 0.0f;
    float orbitPitch = 0.0f;
};
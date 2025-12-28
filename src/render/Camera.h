#pragma once
#include <array>

struct Camera {
    float pos[3] = {0.f, 1.6f, 3.f};
    float yaw = -90.f;
    float pitch = 0.f;
    float speed = 4.f;
    float sensitivity = 0.1f;
    float fov = 60.f;
    std::array<float, 16> view() const;
    std::array<float, 16> proj(float aspect) const;
};

void cameraForwardRight(const Camera& c, float outForward[3], float outRight[3]);
std::array<float,16> lookAt(const float eye[3], const float center[3], const float up[3]);
std::array<float,16> perspective(float fovDeg, float aspect, float znear, float zfar);


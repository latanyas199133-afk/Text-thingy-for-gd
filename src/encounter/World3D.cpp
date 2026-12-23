#include "World3D.hpp"

#include <algorithm>
#include <cmath>

namespace nightmare::world3d {
namespace {
constexpr float kPi = 3.14159265358979323846f;

Vec3 subtract(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}
float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
float magnitude(Vec3 value) {
    return std::sqrt(dot(value, value));
}
Vec3 normalized(Vec3 value, Vec3 fallback) {
    const float length = magnitude(value);
    if (!std::isfinite(length) || length < 0.00001f) return fallback;
    return {value.x / length, value.y / length, value.z / length};
}
bool finite(Vec3 value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
} // namespace

void Camera3D::setPosition(Vec3 position) {
    if (finite(position)) m_position = position;
}

void Camera3D::setTarget(Vec3 target) {
    if (finite(target) && magnitude(subtract(target, m_position)) > 0.0001f) {
        m_target = target;
    }
}

void Camera3D::setPerspective(float verticalFovDegrees, float aspectRatio,
                              float nearPlane, float farPlane) {
    if (!std::isfinite(verticalFovDegrees) || !std::isfinite(aspectRatio) ||
        !std::isfinite(nearPlane) || !std::isfinite(farPlane)) return;
    m_verticalFovDegrees = std::clamp(verticalFovDegrees, 20.0f, 110.0f);
    m_aspectRatio = std::clamp(aspectRatio, 0.1f, 10.0f);
    m_nearPlane = std::clamp(nearPlane, 0.01f, 10.0f);
    m_farPlane = std::clamp(farPlane, m_nearPlane + 0.1f, 10000.0f);
}

ScreenPoint Camera3D::project(Vec3 worldPoint, float viewportWidth,
                              float viewportHeight) const {
    ScreenPoint result{};
    if (!finite(worldPoint) || !std::isfinite(viewportWidth) ||
        !std::isfinite(viewportHeight) || viewportWidth <= 0.0f ||
        viewportHeight <= 0.0f) return result;

    const Vec3 forward = normalized(subtract(m_target, m_position), {0.0f, 0.0f, -1.0f});
    const Vec3 right = normalized(cross(forward, {0.0f, 1.0f, 0.0f}), {1.0f, 0.0f, 0.0f});
    const Vec3 up = normalized(cross(right, forward), {0.0f, 1.0f, 0.0f});
    const Vec3 relative = subtract(worldPoint, m_position);
    const float cameraX = dot(relative, right);
    const float cameraY = dot(relative, up);
    const float cameraDepth = dot(relative, forward);
    result.depth = cameraDepth;

    if (cameraDepth < m_nearPlane || cameraDepth > m_farPlane) return result;

    const float tangent = std::tan(m_verticalFovDegrees * (kPi / 360.0f));
    if (!std::isfinite(tangent) || tangent <= 0.0f) return result;
    const float normalizedX = cameraX / (cameraDepth * tangent * m_aspectRatio);
    const float normalizedY = cameraY / (cameraDepth * tangent);
    result.x = (normalizedX * 0.5f + 0.5f) * viewportWidth;
    result.y = (normalizedY * 0.5f + 0.5f) * viewportHeight;
    result.visible = normalizedX >= -1.0f && normalizedX <= 1.0f &&
                     normalizedY >= -1.0f && normalizedY <= 1.0f;
    return result;
}

Vec3 Camera3D::position() const {
    return m_position;
}

Vec3 Camera3D::forward() const {
    return normalized(subtract(m_target, m_position), {0.0f, 0.0f, -1.0f});
}

float distance(Vec3 a, Vec3 b) {
    if (!finite(a) || !finite(b)) return 0.0f;
    return magnitude(subtract(a, b));
}

} // namespace nightmare::world3d

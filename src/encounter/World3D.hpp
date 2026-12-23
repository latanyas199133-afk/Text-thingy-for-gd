#pragma once

namespace nightmare::world3d {

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ScreenPoint {
    float x = 0.0f;
    float y = 0.0f;
    float depth = 0.0f;
    bool visible = false;
};

// Renderer-independent camera math. Coordinates use +Y as up and -Z as
// forward, matching the conventional OpenGL right-handed view space.
class Camera3D {
public:
    void setPosition(Vec3 position);
    void setTarget(Vec3 target);
    void setPerspective(float verticalFovDegrees, float aspectRatio,
                        float nearPlane, float farPlane);
    [[nodiscard]] ScreenPoint project(Vec3 worldPoint, float viewportWidth,
                                      float viewportHeight) const;
    [[nodiscard]] Vec3 position() const;
    [[nodiscard]] Vec3 forward() const;

private:
    Vec3 m_position{0.0f, 2.0f, 6.0f};
    Vec3 m_target{0.0f, 1.0f, 0.0f};
    float m_verticalFovDegrees = 65.0f;
    float m_aspectRatio = 16.0f / 9.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 300.0f;
};

[[nodiscard]] float distance(Vec3 a, Vec3 b);

} // namespace nightmare::world3d

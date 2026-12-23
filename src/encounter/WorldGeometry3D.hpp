#pragma once

#include "World3D.hpp"

#include <cstdint>
#include <vector>

namespace nightmare::world3d {

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

struct Vertex {
    Vec3 position{};
    Color color{};
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint16_t> indices;
    [[nodiscard]] bool valid() const;
};

struct WorldLandmark {
    enum class Kind : std::uint8_t { Ground, Tree, RuinedPillar, Stone };
    Kind kind = Kind::Ground;
    Vec3 position{};
    float scale = 1.0f;
};

// Builds real indexed triangle meshes in world coordinates. No screen-space
// sprites are involved; a renderer can consume these buffers directly.
class GeometryBuilder {
public:
    static Mesh makeGround(float halfExtent, Color color);
    static Mesh makeBox(Vec3 center, Vec3 halfSize, Color color);
    static Mesh makeTree(Vec3 base, float trunkHeight, float crownHeight,
                         float crownRadius, Color trunk, Color leaves,
                         unsigned int radialSegments = 7);
    static Mesh makePillar(Vec3 base, float width, float height, Color stone);
};

[[nodiscard]] std::vector<WorldLandmark> makeForestLandmarks();

} // namespace nightmare::world3d

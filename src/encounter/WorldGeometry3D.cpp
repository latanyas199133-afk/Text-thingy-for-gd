#include "WorldGeometry3D.hpp"

#include <cmath>

namespace nightmare::world3d {
namespace {
void triangle(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Color color) {
    if (mesh.vertices.size() > 65532u) return;
    const auto base = static_cast<std::uint16_t>(mesh.vertices.size());
    mesh.vertices.push_back({a, color});
    mesh.vertices.push_back({b, color});
    mesh.vertices.push_back({c, color});
    mesh.indices.push_back(base);
    mesh.indices.push_back(static_cast<std::uint16_t>(base + 1u));
    mesh.indices.push_back(static_cast<std::uint16_t>(base + 2u));
}
void quad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color color) {
    triangle(mesh, a, b, c, color);
    triangle(mesh, a, c, d, color);
}
} // namespace

bool Mesh::valid() const {
    if (vertices.empty() || indices.empty() || indices.size() % 3u != 0u) return false;
    for (const auto index : indices) {
        if (index >= vertices.size()) return false;
    }
    for (const auto& vertex : vertices) {
        if (!std::isfinite(vertex.position.x) || !std::isfinite(vertex.position.y) ||
            !std::isfinite(vertex.position.z) || !std::isfinite(vertex.color.r) ||
            !std::isfinite(vertex.color.g) || !std::isfinite(vertex.color.b) ||
            !std::isfinite(vertex.color.a)) return false;
    }
    return true;
}

Mesh GeometryBuilder::makeGround(float halfExtent, Color color) {
    Mesh mesh;
    if (!std::isfinite(halfExtent) || halfExtent <= 0.0f) return mesh;
    const float h = halfExtent;
    quad(mesh, {-h, 0.0f, -h}, {h, 0.0f, -h},
         {h, 0.0f, h}, {-h, 0.0f, h}, color);
    return mesh;
}

Mesh GeometryBuilder::makeBox(Vec3 center, Vec3 halfSize, Color color) {
    Mesh mesh;
    if (!std::isfinite(center.x) || !std::isfinite(center.y) ||
        !std::isfinite(center.z) || !std::isfinite(halfSize.x) ||
        !std::isfinite(halfSize.y) || !std::isfinite(halfSize.z) ||
        halfSize.x <= 0.0f || halfSize.y <= 0.0f || halfSize.z <= 0.0f) return mesh;
    const float x0=center.x-halfSize.x, x1=center.x+halfSize.x;
    const float y0=center.y-halfSize.y, y1=center.y+halfSize.y;
    const float z0=center.z-halfSize.z, z1=center.z+halfSize.z;
    quad(mesh,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},color);
    quad(mesh,{x1,y0,z0},{x0,y0,z0},{x0,y1,z0},{x1,y1,z0},color);
    quad(mesh,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},color);
    quad(mesh,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},color);
    quad(mesh,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},color);
    quad(mesh,{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},color);
    return mesh;
}

Mesh GeometryBuilder::makeTree(Vec3 base, float trunkHeight, float crownHeight,
                               float crownRadius, Color trunk, Color leaves,
                               unsigned int radialSegments) {
    Mesh mesh;
    if (radialSegments < 3u || radialSegments > 24u ||
        !std::isfinite(trunkHeight) || !std::isfinite(crownHeight) ||
        !std::isfinite(crownRadius) || trunkHeight <= 0.0f ||
        crownHeight <= 0.0f || crownRadius <= 0.0f) return mesh;
    const auto trunkMesh = makeBox(
        {base.x, base.y + trunkHeight * 0.5f, base.z},
        {crownRadius * 0.16f, trunkHeight * 0.5f, crownRadius * 0.16f}, trunk);
    mesh = trunkMesh;
    const float bottomY = base.y + trunkHeight;
    const float topY = bottomY + crownHeight;
    constexpr float pi = 3.14159265358979323846f;
    for (unsigned int i = 0; i < radialSegments; ++i) {
        const float a0 = (2.0f * pi * static_cast<float>(i)) /
                         static_cast<float>(radialSegments);
        const float a1 = (2.0f * pi * static_cast<float>(i + 1u)) /
                         static_cast<float>(radialSegments);
        const Vec3 p0{base.x + std::cos(a0)*crownRadius, bottomY,
                      base.z + std::sin(a0)*crownRadius};
        const Vec3 p1{base.x + std::cos(a1)*crownRadius, bottomY,
                      base.z + std::sin(a1)*crownRadius};
        const Vec3 tip{base.x, topY, base.z};
        triangle(mesh, p0, p1, tip, leaves);
        triangle(mesh, {base.x,bottomY,base.z}, p1, p0, leaves);
    }
    return mesh;
}

Mesh GeometryBuilder::makePillar(Vec3 base, float width, float height, Color stone) {
    if (!std::isfinite(width) || !std::isfinite(height) || width <= 0.0f || height <= 0.0f) {
        return {};
    }
    Mesh mesh = makeBox({base.x, base.y + height*0.5f, base.z},
                        {width*0.5f, height*0.5f, width*0.5f}, stone);
    const Color cap{stone.r*1.18f, stone.g*1.18f, stone.b*1.18f, stone.a};
    Mesh top = makeBox({base.x, base.y + height + width*0.08f, base.z},
                       {width*0.68f, width*0.08f, width*0.68f}, cap);
    const auto offset = static_cast<std::uint16_t>(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), top.vertices.begin(), top.vertices.end());
    for (auto index : top.indices) mesh.indices.push_back(static_cast<std::uint16_t>(offset + index));
    return mesh;
}

std::vector<WorldLandmark> makeForestLandmarks() {
    // Landmarks define readable environmental regions; no writings are placed
    // here yet. Their final locations depend on traversal and sightline design.
    return {
        {WorldLandmark::Kind::Ground, {0.0f, 0.0f, 0.0f}, 36.0f},
        {WorldLandmark::Kind::Tree, {-11.0f, 0.0f, -7.0f}, 1.0f},
        {WorldLandmark::Kind::Tree, {-16.0f, 0.0f, 4.0f}, 1.2f},
        {WorldLandmark::Kind::Tree, {12.0f, 0.0f, -10.0f}, 1.1f},
        {WorldLandmark::Kind::Tree, {17.0f, 0.0f, 2.0f}, 0.9f},
        {WorldLandmark::Kind::RuinedPillar, {-5.0f, 0.0f, -13.0f}, 1.0f},
        {WorldLandmark::Kind::RuinedPillar, {7.0f, 0.0f, -15.0f}, 0.8f},
        {WorldLandmark::Kind::Stone, {-3.0f, 0.0f, 5.0f}, 1.0f},
        {WorldLandmark::Kind::Stone, {5.0f, 0.0f, 8.0f}, 1.4f}
    };
}

} // namespace nightmare::world3d

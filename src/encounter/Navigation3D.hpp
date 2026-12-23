#pragma once

#include "World3D.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nightmare::world3d {

class NavigationGrid {
public:
    NavigationGrid(int width, int depth, float originX, float originZ, float cellSize);

    bool valid() const;
    void setBlocked(int x, int z, bool blocked = true);
    bool isBlocked(int x, int z) const;
    bool hasLineOfSight(Vec3 from, Vec3 to) const;
    std::vector<Vec3> findPath(Vec3 start, Vec3 goal) const;

    int width() const { return m_width; }
    int depth() const { return m_depth; }

private:
    bool toCell(Vec3 point, int& x, int& z) const;
    Vec3 toWorld(int x, int z) const;
    std::size_t index(int x, int z) const;

    int m_width = 0;
    int m_depth = 0;
    float m_originX = 0.0f;
    float m_originZ = 0.0f;
    float m_cellSize = 1.0f;
    std::vector<std::uint8_t> m_blocked;
};

} // namespace nightmare::world3d

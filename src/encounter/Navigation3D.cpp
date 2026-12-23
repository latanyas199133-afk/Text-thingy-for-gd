#include "Navigation3D.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace nightmare::world3d {
namespace {
struct OpenNode {
    int x = 0;
    int z = 0;
    float score = 0.0f;
};
struct HigherScore {
    bool operator()(const OpenNode& a, const OpenNode& b) const {
        return a.score > b.score;
    }
};
constexpr int kDirections[8][2] = {
    {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}
};
float heuristic(int x, int z, int gx, int gz) {
    const float dx=static_cast<float>(x-gx);
    const float dz=static_cast<float>(z-gz);
    return std::sqrt(dx*dx+dz*dz);
}
}

NavigationGrid::NavigationGrid(int width, int depth, float originX, float originZ, float cellSize)
  : m_width(width), m_depth(depth), m_originX(originX), m_originZ(originZ), m_cellSize(cellSize) {
    if (valid()) m_blocked.assign(static_cast<std::size_t>(width)*static_cast<std::size_t>(depth),0);
    else { m_width=0; m_depth=0; }
}

bool NavigationGrid::valid() const {
    return m_width>0 && m_depth>0 && m_width<=512 && m_depth<=512 &&
        std::isfinite(m_originX) && std::isfinite(m_originZ) &&
        std::isfinite(m_cellSize) && m_cellSize>0.0f;
}

std::size_t NavigationGrid::index(int x, int z) const {
    return static_cast<std::size_t>(z)*static_cast<std::size_t>(m_width)+static_cast<std::size_t>(x);
}

void NavigationGrid::setBlocked(int x, int z, bool blocked) {
    if (!valid() || x<0 || z<0 || x>=m_width || z>=m_depth) return;
    m_blocked[index(x,z)]=blocked?1u:0u;
}

bool NavigationGrid::isBlocked(int x, int z) const {
    if (!valid() || x<0 || z<0 || x>=m_width || z>=m_depth) return true;
    return m_blocked[index(x,z)]!=0;
}

bool NavigationGrid::hasLineOfSight(Vec3 from, Vec3 to) const {
    int startX=0,startZ=0,endX=0,endZ=0;
    if (!toCell(from,startX,startZ) || !toCell(to,endX,endZ)) return false;
    const float dx=to.x-from.x, dz=to.z-from.z;
    const float span=std::sqrt(dx*dx+dz*dz);
    const int samples=std::max(1,static_cast<int>(std::ceil(span/(m_cellSize*0.2f))));
    for(int i=1;i<samples;++i) {
        const float t=static_cast<float>(i)/static_cast<float>(samples);
        const int x=static_cast<int>(std::floor((from.x+dx*t-m_originX)/m_cellSize));
        const int z=static_cast<int>(std::floor((from.z+dz*t-m_originZ)/m_cellSize));
        if(isBlocked(x,z)) return false;
    }
    return true;
}

bool NavigationGrid::toCell(Vec3 point, int& x, int& z) const {
    if (!valid() || !std::isfinite(point.x) || !std::isfinite(point.z)) return false;
    x=static_cast<int>(std::floor((point.x-m_originX)/m_cellSize));
    z=static_cast<int>(std::floor((point.z-m_originZ)/m_cellSize));
    return x>=0 && z>=0 && x<m_width && z<m_depth;
}

Vec3 NavigationGrid::toWorld(int x, int z) const {
    return {m_originX+(static_cast<float>(x)+0.5f)*m_cellSize,0.0f,
            m_originZ+(static_cast<float>(z)+0.5f)*m_cellSize};
}

std::vector<Vec3> NavigationGrid::findPath(Vec3 start, Vec3 goal) const {
    int sx=0,sz=0,gx=0,gz=0;
    if (!toCell(start,sx,sz) || !toCell(goal,gx,gz) ||
        isBlocked(sx,sz) || isBlocked(gx,gz)) return {};
    const std::size_t count=m_blocked.size();
    const float infinity=std::numeric_limits<float>::infinity();
    std::vector<float> costs(count,infinity);
    std::vector<int> parents(count,-1);
    std::vector<std::uint8_t> closed(count,0);
    auto cellIndex=[this](int x,int z){return static_cast<int>(index(x,z));};
    const int first=cellIndex(sx,sz), last=cellIndex(gx,gz);
    std::priority_queue<OpenNode,std::vector<OpenNode>,HigherScore> open;
    costs[static_cast<std::size_t>(first)]=0.0f;
    open.push({sx,sz,heuristic(sx,sz,gx,gz)});
    while(!open.empty()) {
        const OpenNode current=open.top(); open.pop();
        const int currentIndex=cellIndex(current.x,current.z);
        if(closed[static_cast<std::size_t>(currentIndex)]) continue;
        if(currentIndex==last) break;
        closed[static_cast<std::size_t>(currentIndex)]=1;
        for(const auto& direction:kDirections) {
            const int nx=current.x+direction[0], nz=current.z+direction[1];
            if(isBlocked(nx,nz)) continue;
            // Do not cut diagonally through the corner of two solid cells.
            if(direction[0]!=0 && direction[1]!=0 &&
               (isBlocked(current.x+direction[0],current.z) ||
                isBlocked(current.x,current.z+direction[1]))) continue;
            const int next=cellIndex(nx,nz);
            if(closed[static_cast<std::size_t>(next)]) continue;
            const float step=(direction[0]!=0 && direction[1]!=0)?1.41421356f:1.0f;
            const float candidate=costs[static_cast<std::size_t>(currentIndex)]+step;
            if(candidate>=costs[static_cast<std::size_t>(next)]) continue;
            costs[static_cast<std::size_t>(next)]=candidate;
            parents[static_cast<std::size_t>(next)]=currentIndex;
            open.push({nx,nz,candidate+heuristic(nx,nz,gx,gz)});
        }
    }
    if(first!=last && parents[static_cast<std::size_t>(last)]<0) return {};
    std::vector<Vec3> reversed;
    for(int cursor=last;cursor>=0;cursor=parents[static_cast<std::size_t>(cursor)]) {
        const int x=cursor%m_width, z=cursor/m_width;
        reversed.push_back(toWorld(x,z));
        if(cursor==first) break;
    }
    if(reversed.empty() || (first!=last &&
       (static_cast<int>(std::floor((reversed.back().x-m_originX)/m_cellSize))!=sx ||
        static_cast<int>(std::floor((reversed.back().z-m_originZ)/m_cellSize))!=sz))) return {};
    std::reverse(reversed.begin(),reversed.end());
    return reversed;
}

} // namespace nightmare::world3d

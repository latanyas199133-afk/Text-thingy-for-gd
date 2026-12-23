#pragma once

#include <Geode/Geode.hpp>
#include "WorldGeometry3D.hpp"

#include <vector>

namespace nightmare::world3d {

// Isolated GLES2 proof-of-concept node. It owns only its shader and CPU mesh
// buffers; it never replaces Geometry Dash's renderer or touches save data.
class RendererNode final : public cocos2d::CCNode {
public:
    static RendererNode* create();
    bool init() override;
    void onEnter() override;
    void onExit() override;
    void draw() override;

private:
    bool buildMeshes();
    bool ensureProgram();
    void releaseProgram();

    GLuint m_program = 0;
    GLint m_mvpLocation = -1;
    GLint m_positionLocation = -1;
    GLint m_colorLocation = -1;
    std::vector<Mesh> m_meshes;
};

} // namespace nightmare::world3d

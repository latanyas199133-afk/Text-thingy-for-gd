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
    // This renderer computes its own view/projection matrices and has no
    // transformed children. Skip Cocos' matrix-stack visit path entirely.
    void visit() override;
    void draw() override;
    void setPlayerPose(Vec3 position, Vec3 forward);
    void setHorrorPose(Vec3 position, float opacity, float timeSeconds);

private:
    bool buildMeshes();
    bool ensureProgram();
    void releaseProgram();

    GLuint m_program = 0;
    GLuint m_vertexBuffer = 0;
    GLuint m_indexBuffer = 0;
    GLint m_mvpLocation = -1;
    GLint m_positionLocation = -1;
    GLint m_colorLocation = -1;
    GLint m_opacityLocation = -1;
    std::vector<Mesh> m_meshes;
    Mesh m_playerMesh;
    Mesh m_horrorMesh;
    Vec3 m_horrorPosition{0.0f, 0.0f, -8.0f};
    float m_horrorOpacity = 0.0f;
    float m_horrorTime = 0.0f;
    GLint m_timeLocation = -1;
    GLint m_glitchLocation = -1;
    Vec3 m_playerPosition{0.0f, 0.0f, 0.0f};
    Vec3 m_playerForward{0.0f, 0.0f, 1.0f};
};

} // namespace nightmare::world3d

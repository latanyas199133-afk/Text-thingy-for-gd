#include "RendererNode3D.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

using namespace geode::prelude;

namespace nightmare::world3d {
namespace {
constexpr float kPi = 3.14159265358979323846f;
struct Mat4 { float v[16]{}; };
struct AttributeState {
    GLint enabled = 0;
    GLint size = 4;
    GLint type = GL_FLOAT;
    GLint normalized = GL_FALSE;
    GLint stride = 0;
    GLint buffer = 0;
    void* pointer = nullptr;
};

Mat4 identity() {
    Mat4 m{};
    m.v[0]=m.v[5]=m.v[10]=m.v[15]=1.0f;
    return m;
}
Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 out{};
    for (int col=0; col<4; ++col)
        for (int row=0; row<4; ++row)
            for (int k=0; k<4; ++k)
                out.v[col*4+row] += a.v[k*4+row] * b.v[col*4+k];
    return out;
}
Mat4 perspective(float fov, float aspect, float nearPlane, float farPlane) {
    Mat4 m{};
    const float f=1.0f/std::tan(fov*0.5f);
    m.v[0]=f/aspect; m.v[5]=f;
    m.v[10]=(farPlane+nearPlane)/(nearPlane-farPlane);
    m.v[11]=-1.0f;
    m.v[14]=(2.0f*farPlane*nearPlane)/(nearPlane-farPlane);
    return m;
}
Vec3 normalize(Vec3 a) {
    const float len=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);
    if (len<0.00001f) return {0.0f,0.0f,-1.0f};
    return {a.x/len,a.y/len,a.z/len};
}
float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
Mat4 translation(Vec3 p) {
    Mat4 m=identity();
    m.v[12]=p.x; m.v[13]=p.y; m.v[14]=p.z;
    return m;
}
Mat4 rotationY(float angle) {
    Mat4 m=identity();
    const float co=std::cos(angle), si=std::sin(angle);
    m.v[0]=co; m.v[2]=-si; m.v[8]=si; m.v[10]=co;
    return m;
}
void appendMesh(Mesh& destination, const Mesh& source) {
    if (destination.vertices.size()+source.vertices.size()>65535u) return;
    const auto offset=static_cast<std::uint16_t>(destination.vertices.size());
    destination.vertices.insert(destination.vertices.end(),source.vertices.begin(),source.vertices.end());
    for (const auto index : source.indices)
        destination.indices.push_back(static_cast<std::uint16_t>(offset+index));
}
Mat4 lookAt(Vec3 eye, Vec3 target) {
    const Vec3 f=normalize({target.x-eye.x,target.y-eye.y,target.z-eye.z});
    const Vec3 s=normalize(cross(f,{0.0f,1.0f,0.0f}));
    const Vec3 u=cross(s,f);
    Mat4 m=identity();
    m.v[0]=s.x; m.v[4]=s.y; m.v[8]=s.z;
    m.v[1]=u.x; m.v[5]=u.y; m.v[9]=u.z;
    m.v[2]=-f.x; m.v[6]=-f.y; m.v[10]=-f.z;
    m.v[12]=-dot(s,eye); m.v[13]=-dot(u,eye); m.v[14]=dot(f,eye);
    return m;
}
GLuint compileShader(GLenum type, const char* source) {
    const GLuint shader=glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);
    GLint ok=GL_FALSE;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (ok!=GL_TRUE) {
        GLint length=0; glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&length);
        if (length>1) {
            std::string logText(static_cast<std::size_t>(length), '\0');
            glGetShaderInfoLog(shader,length,nullptr,logText.data());
            log::error("Nightmare Engine 3D vertex/fragment shader: {}",logText);
        }
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
} // namespace

RendererNode* RendererNode::create() {
    auto* node=new RendererNode();
    if (node && node->init()) {
        node->autorelease();
        return node;
    }
    CC_SAFE_DELETE(node);
    return nullptr;
}

bool RendererNode::init() {
    if (!CCNode::init()) return false;
    return buildMeshes();
}

void RendererNode::onEnter() {
    CCNode::onEnter();
    // GL resources are created lazily from draw(), when a context is current.
}

void RendererNode::visit() {
    // This node owns a complete GLES camera and has no Cocos-rendered
    // children. Calling CCNode::visit() would push/pop Cocos' kmMat4 stack
    // around a draw pass that never uses that transform. Bypassing that
    // unnecessary stack path isolates it from scene-draw hooks while
    // preserving normal visibility and parent z-order.
    if (!isVisible()) return;
    draw();
}

void RendererNode::onExit() {
    releaseProgram();
    if (m_vertexBuffer) glDeleteBuffers(1, &m_vertexBuffer);
    if (m_indexBuffer) glDeleteBuffers(1, &m_indexBuffer);
    m_vertexBuffer = 0;
    m_indexBuffer = 0;
    CCNode::onExit();
}

bool RendererNode::buildMeshes() {
    const Color ground{0.055f,0.16f,0.095f,1.0f};
    const Color bark{0.19f,0.105f,0.055f,1.0f};
    const Color leavesA{0.035f,0.19f,0.085f,1.0f};
    const Color leavesB{0.055f,0.25f,0.12f,1.0f};
    const Color stone{0.29f,0.31f,0.29f,1.0f};
    const Color path{0.24f,0.19f,0.13f,1.0f};
    m_meshes.push_back(GeometryBuilder::makeGround(40.0f,ground));
    // Winding path built from connected 3D slabs, not a screen-space texture.
    m_meshes.push_back(GeometryBuilder::makeBox({0.0f,0.035f,1.0f},{2.2f,0.035f,13.0f},path));
    m_meshes.push_back(GeometryBuilder::makeBox({-2.8f,0.04f,-5.0f},{1.2f,0.04f,4.0f},path));
    m_meshes.push_back(GeometryBuilder::makeBox({2.6f,0.04f,-13.0f},{1.2f,0.04f,4.0f},path));
    m_meshes.push_back(GeometryBuilder::makeTree({-8.0f,0.0f,-4.0f},3.5f,5.4f,2.1f,bark,leavesA));
    m_meshes.push_back(GeometryBuilder::makeTree({-13.0f,0.0f,-12.0f},4.2f,6.0f,2.5f,bark,leavesB));
    m_meshes.push_back(GeometryBuilder::makeTree({8.0f,0.0f,-7.0f},3.8f,5.8f,2.3f,bark,leavesB));
    m_meshes.push_back(GeometryBuilder::makeTree({14.0f,0.0f,-16.0f},4.0f,6.4f,2.6f,bark,leavesA));
    m_meshes.push_back(GeometryBuilder::makePillar({-4.8f,0.0f,-18.0f},1.6f,4.6f,stone));
    m_meshes.push_back(GeometryBuilder::makePillar({5.5f,0.0f,-21.0f},1.8f,3.4f,stone));
    m_meshes.push_back(GeometryBuilder::makeBox({-5.5f,0.55f,-5.0f},{1.1f,0.55f,0.8f},{0.22f,0.25f,0.22f,1.0f}));
    m_meshes.push_back(GeometryBuilder::makeBox({5.8f,0.42f,-10.0f},{0.8f,0.42f,1.1f},{0.25f,0.27f,0.23f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({0.0f,1.02f,0.0f},
        {0.34f,0.48f,0.23f},{0.22f,0.31f,0.39f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({0.0f,1.72f,0.02f},
        {0.23f,0.24f,0.22f},{0.58f,0.43f,0.29f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({-0.19f,0.39f,0.0f},
        {0.13f,0.38f,0.15f},{0.13f,0.16f,0.19f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({0.19f,0.39f,0.0f},
        {0.13f,0.38f,0.15f},{0.13f,0.16f,0.19f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({-0.43f,1.03f,0.0f},
        {0.11f,0.42f,0.13f},{0.49f,0.35f,0.25f,1.0f}));
    appendMesh(m_playerMesh,GeometryBuilder::makeBox({0.43f,1.03f,0.0f},
        {0.11f,0.42f,0.13f},{0.49f,0.35f,0.25f,1.0f}));

    // The Horror is deliberately not humanoid: it is a broken spatial signal
    // made of disconnected scanline slabs, offset fragments and floating shards.
    const Color voidInk{0.012f,0.008f,0.025f,0.92f};
    const Color redTear{0.72f,0.035f,0.09f,0.88f};
    const Color cyanTear{0.08f,0.68f,0.78f,0.82f};
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({-0.42f,2.18f,0.0f},
        {0.55f,0.075f,0.10f},voidInk));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({0.52f,1.94f,0.04f},
        {0.36f,0.065f,0.09f},redTear));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({-0.08f,1.70f,-0.03f},
        {0.78f,0.09f,0.11f},voidInk));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({-0.62f,1.42f,0.02f},
        {0.28f,0.055f,0.08f},cyanTear));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({0.28f,1.35f,-0.04f},
        {0.58f,0.07f,0.10f},redTear));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({-0.18f,1.08f,0.03f},
        {0.42f,0.06f,0.08f},voidInk));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({-1.02f,2.35f,0.0f},
        {0.12f,0.16f,0.07f},cyanTear));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({0.94f,1.78f,0.02f},
        {0.16f,0.11f,0.06f},voidInk));
    appendMesh(m_horrorMesh,GeometryBuilder::makeBox({0.72f,0.86f,-0.02f},
        {0.10f,0.22f,0.06f},redTear));
    return !m_meshes.empty() && m_playerMesh.valid() && m_horrorMesh.valid();
}

void RendererNode::setPlayerPose(Vec3 position, Vec3 forward) {
    if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
        !std::isfinite(position.z) || !std::isfinite(forward.x) ||
        !std::isfinite(forward.z)) return;
    m_playerPosition=position;
    const float length=std::sqrt(forward.x*forward.x+forward.z*forward.z);
    if (length>0.0001f)
        m_playerForward={forward.x/length,0.0f,forward.z/length};
}

void RendererNode::setHorrorPose(Vec3 position, float opacity, float timeSeconds) {
    if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
        !std::isfinite(position.z) || !std::isfinite(opacity) ||
        !std::isfinite(timeSeconds)) return;
    m_horrorPosition=position;
    m_horrorOpacity=std::max(0.0f,std::min(1.0f,opacity));
    m_horrorTime=timeSeconds;
}

bool RendererNode::ensureProgram() {
    if (m_program) return true;
    static constexpr char vertexSource[] =
        "attribute vec3 a_position; attribute vec4 a_color; uniform mat4 u_mvp; "
        "uniform float u_time; uniform float u_glitch; varying vec4 v_color; "
        "void main(){ vec3 p=a_position; "
        "float band=step(0.86,fract(sin(floor(p.y*13.0)+u_time*8.0)*43758.5453)); "
        "float noise=fract(sin(p.y*91.0+u_time*23.0)*43758.5453)-0.5; "
        "p.x+=(noise*0.22+band*0.48)*u_glitch; "
        "gl_Position=u_mvp*vec4(p,1.0); v_color=a_color; }";
    static constexpr char fragmentSource[] =
        "precision mediump float; varying vec4 v_color; uniform float u_opacity; "
        "void main(){ gl_FragColor=vec4(v_color.rgb,v_color.a*u_opacity); }";
    const GLuint vs=compileShader(GL_VERTEX_SHADER,vertexSource);
    const GLuint fs=compileShader(GL_FRAGMENT_SHADER,fragmentSource);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }
    const GLuint program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glBindAttribLocation(program,0,"a_position");
    glBindAttribLocation(program,1,"a_color");
    glLinkProgram(program);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked=GL_FALSE;
    glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (linked!=GL_TRUE) {
        GLint length=0; glGetProgramiv(program,GL_INFO_LOG_LENGTH,&length);
        if (length>1) {
            std::string info(static_cast<std::size_t>(length),'\0');
            glGetProgramInfoLog(program,length,nullptr,info.data());
            log::error("Nightmare Engine 3D program link: {}",info);
        }
        glDeleteProgram(program);
        return false;
    }
    m_program=program;
    m_mvpLocation=glGetUniformLocation(program,"u_mvp");
    m_opacityLocation=glGetUniformLocation(program,"u_opacity");
    m_timeLocation=glGetUniformLocation(program,"u_time");
    m_glitchLocation=glGetUniformLocation(program,"u_glitch");
    if (m_mvpLocation < 0 || m_opacityLocation < 0 ||
        m_timeLocation < 0 || m_glitchLocation < 0) {
        glDeleteProgram(program);
        m_program=0;
        return false;
    }
    m_positionLocation=0;
    m_colorLocation=1;
    return true;
}

void RendererNode::releaseProgram() {
    if (m_program) glDeleteProgram(m_program);
    m_program=0;
    m_mvpLocation=-1;
    m_opacityLocation=-1;
    m_timeLocation=-1;
    m_glitchLocation=-1;
}

void RendererNode::draw() {
    if (m_meshes.empty() || !ensureProgram()) return;

    GLint depthBits = 0;
    GLint viewport[4]{};
    glGetIntegerv(GL_DEPTH_BITS, &depthBits);
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (depthBits <= 0 || viewport[2] <= 0 || viewport[3] <= 0) return;

    // Snapshot every GLES state this pass changes. Geometry Dash, QOLMod and
    // other mods share one GLES context; leaving even a seemingly harmless
    // state behind can corrupt a later renderer's assumptions.
    GLint oldProgram = 0, oldArrayBuffer = 0, oldElementBuffer = 0;
    GLint oldDepthFunc = GL_LESS, oldBlendSrcRGB = GL_ONE, oldBlendDstRGB = GL_ZERO;
    GLint oldBlendSrcAlpha = GL_ONE, oldBlendDstAlpha = GL_ZERO;
    GLboolean oldDepthMask = GL_TRUE;
    GLboolean hadDepth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean hadBlend = glIsEnabled(GL_BLEND);
    GLboolean hadCull = glIsEnabled(GL_CULL_FACE);
    GLfloat oldClearDepth = 1.0f;
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldArrayBuffer);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &oldElementBuffer);
    glGetIntegerv(GL_DEPTH_FUNC, &oldDepthFunc);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);
    glGetFloatv(GL_DEPTH_CLEAR_VALUE, &oldClearDepth);
    glGetIntegerv(GL_BLEND_SRC_RGB, &oldBlendSrcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &oldBlendDstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &oldBlendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &oldBlendDstAlpha);

    struct AttribState {
        GLint enabled = GL_FALSE;
        GLint size = 4;
        GLint type = GL_FLOAT;
        GLint normalized = GL_FALSE;
        GLint stride = 0;
        GLint buffer = 0;
        void* pointer = nullptr;
    };
    AttribState oldAttribs[2]{};
    const GLuint attribs[2] = {
        static_cast<GLuint>(m_positionLocation),
        static_cast<GLuint>(m_colorLocation)
    };
    for (int i = 0; i < 2; ++i) {
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_ENABLED, &oldAttribs[i].enabled);
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_SIZE, &oldAttribs[i].size);
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_TYPE, &oldAttribs[i].type);
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &oldAttribs[i].normalized);
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_STRIDE, &oldAttribs[i].stride);
        glGetVertexAttribiv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &oldAttribs[i].buffer);
        glGetVertexAttribPointerv(attribs[i], GL_VERTEX_ATTRIB_ARRAY_POINTER, &oldAttribs[i].pointer);
    }

    if (!m_vertexBuffer) glGenBuffers(1, &m_vertexBuffer);
    if (!m_indexBuffer) glGenBuffers(1, &m_indexBuffer);
    if (!m_vertexBuffer || !m_indexBuffer) {
        if (m_vertexBuffer) glDeleteBuffers(1, &m_vertexBuffer);
        if (m_indexBuffer) glDeleteBuffers(1, &m_indexBuffer);
        m_vertexBuffer = 0;
        m_indexBuffer = 0;
        return;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);

    const float width = static_cast<float>(viewport[2]);
    const float height = static_cast<float>(viewport[3]);
    const Mat4 projection = perspective(65.0f * kPi / 180.0f, width / height, 0.1f, 120.0f);
    const Vec3 eye{m_playerPosition.x, m_playerPosition.y + 1.65f, m_playerPosition.z};
    const Vec3 target{eye.x + m_playerForward.x * 3.0f, eye.y - 0.08f,
                      eye.z + m_playerForward.z * 3.0f};
    const Mat4 viewProjection = multiply(projection, lookAt(eye, target));

    glUseProgram(m_program);
    glUniform1f(m_timeLocation, m_horrorTime);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_indexBuffer);
    glEnableVertexAttribArray(attribs[0]);
    glEnableVertexAttribArray(attribs[1]);

    const auto drawMesh = [this](const Mesh& mesh, const Mat4& mvp,
                                 float opacity, float glitch) {
        if (!mesh.valid()) return;
        glBufferData(GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(Vertex)),
            mesh.vertices.data(), GL_STREAM_DRAW);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint16_t)),
            mesh.indices.data(), GL_STREAM_DRAW);
        glVertexAttribPointer(static_cast<GLuint>(m_positionLocation), 3, GL_FLOAT,
            GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
            reinterpret_cast<const void*>(offsetof(Vertex, position)));
        glVertexAttribPointer(static_cast<GLuint>(m_colorLocation), 4, GL_FLOAT,
            GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
            reinterpret_cast<const void*>(offsetof(Vertex, color)));
        glUniformMatrix4fv(m_mvpLocation, 1, GL_FALSE, mvp.v);
        glUniform1f(m_opacityLocation, opacity);
        glUniform1f(m_glitchLocation, glitch);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()),
                       GL_UNSIGNED_SHORT, nullptr);
    };

    for (const auto& mesh : m_meshes) drawMesh(mesh, viewProjection, 1.0f, 0.0f);

    if (m_horrorOpacity > 0.01f) {
        // Keep the Horror on the same opaque depth-tested path as the world.
        // Its glitch appearance comes from fragmented geometry and shader
        // distortion; changing blend/depth-write state only when it activates
        // is unnecessary and risks colliding with other GLES render hooks.
        drawMesh(m_horrorMesh, multiply(viewProjection, translation(m_horrorPosition)),
                 1.0f, 1.0f);
    }

    // Restore vertex attribute descriptors before restoring the shared buffer
    // bindings. This prevents later Cocos/QOLMod draws inheriting our VBO.
    for (int i = 0; i < 2; ++i) {
        glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(oldAttribs[i].buffer));
        glVertexAttribPointer(attribs[i], oldAttribs[i].size,
            static_cast<GLenum>(oldAttribs[i].type),
            static_cast<GLboolean>(oldAttribs[i].normalized),
            oldAttribs[i].stride, oldAttribs[i].pointer);
        if (oldAttribs[i].enabled) glEnableVertexAttribArray(attribs[i]);
        else glDisableVertexAttribArray(attribs[i]);
    }
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(oldArrayBuffer));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLuint>(oldElementBuffer));
    glUseProgram(static_cast<GLuint>(oldProgram));

    glDepthFunc(static_cast<GLenum>(oldDepthFunc));
    glDepthMask(oldDepthMask);
    glClearDepthf(oldClearDepth);
    glBlendFuncSeparate(static_cast<GLenum>(oldBlendSrcRGB),
        static_cast<GLenum>(oldBlendDstRGB), static_cast<GLenum>(oldBlendSrcAlpha),
        static_cast<GLenum>(oldBlendDstAlpha));
    if (hadDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (hadBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (hadCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    ccGLInvalidateStateCache();
}

} // namespace nightmare::world3d

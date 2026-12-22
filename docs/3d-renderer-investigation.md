# True 3D renderer investigation

**Status:** Architecture investigation only. No 3D renderer has been implemented or validated in-game.

## Verified constraints

- Geometry Dash uses a modified Cocos2d-x 2.2.3 engine. Its normal scene graph is a 2D node/sprite system, not a built-in 3D world renderer. See the Geode documentation's Cocos2d overview: https://github.com/auggeeo/Geode-docs/blob/main/handbook/vol1/chap1_4.md
- The Android launcher creates an OpenGL ES 2 context for the Cocos2d renderer. This makes a custom GLES2 rendering path technically plausible on Android64, but does not prove it is safe or performant inside a live Geometry Dash scene. See the launcher integration description: https://deepwiki.com/geode-sdk/android-launcher/2.1-geometrydashactivity
- The current NightmareScene is a flat CCLayerColor scene with labels and buttons. It is not 3D and must not be described as such.

## SDK surface checked against Geode headers

The current Geode SDK source exposes the following relevant Cocos interfaces:

- `CCNode::draw()` is virtual, so a dedicated node can own a draw callback without replacing the scene or hooking the global renderer.
- `CCGLProgram` exposes `initWithVertexShaderByteArray`, `addAttribute`, `link`, `use`, `getUniformLocationForName`, and matrix/vector uniform setters.
- The GL state cache exposes helpers including `ccGLUseProgram`, `ccGLBlendFunc`, texture binding, and VAO binding.

Header references:
- https://github.com/geode-sdk/geode/blob/main/loader/include/Geode/cocos/base_nodes/CCNode.h
- https://github.com/geode-sdk/geode/blob/main/loader/include/Geode/cocos/shaders/CCGLProgram.h
- https://github.com/geode-sdk/geode/blob/main/loader/include/Geode/cocos/shaders/ccGLStateCache.h

This confirms that the SDK has a viable *entry point* for a custom draw node and shader program. It does **not** confirm a safe depth-buffer configuration or complete GL-state save/restore helper. The implementation must explicitly manage and restore every state it changes, and must be compiled against the exact SDK before any Android runtime test. Avoid calling this a working renderer until that proof exists.

## Candidate implementation

Use a dedicated Cocos node that owns a small, isolated GLES2 renderer:

1. Create and compile GLES2 vertex/fragment shaders lazily while the GL context is current.
2. Build simple indexed meshes for the environment, tablet surfaces, and the first Horror silhouette. Use perspective projection and a camera/view matrix; actual depth must come from 3D vertex coordinates and depth testing, not scaling sprites to imitate depth.
3. Render from the node's draw hook within the existing Cocos frame, with a bounded vertex/index budget suitable for Android.
4. Save and restore every GL state the renderer changes (program, buffers, active texture, blend, depth test/write, cull, viewport, and vertex attribute state where applicable). Never assume Cocos leaves a particular state active.
5. Handle context loss/recreation by discarding GL handles and rebuilding resources. Do not persist raw GL handles.
6. Keep the existing menu/exit lifecycle and all notebook state independent of the renderer. No PlayLayer hooks, save-file access, account-data access, or level editing.
7. Add a renderer-off fallback that returns to the safe Cocos-only scene if shader compilation or GL capability checks fail.

## Proof required before calling it 3D

- Android64 CI build succeeds.
- GLES2 shader compilation and mesh rendering are confirmed on an actual supported Geometry Dash Android64 runtime.
- Depth ordering is verified with intersecting/overlapping test meshes and a moving camera.
- Scene entry/exit, pause/resume, and GL context recreation do not leave corrupted GL state or crash.
- Performance is measured on the user's target class of device; no guessed FPS claim.
- A screenshot or video from the actual runtime shows perspective geometry with real depth.

## Current blockers

There is no connected Android device/emulator or live Geometry Dash runtime exposed to this development session. CI can compile the Android64 package and host tests can verify deterministic logic, but neither can prove the custom renderer works in-game. Therefore 3D runtime validation remains **BLOCKED** until a real device/runtime test is available.

## Scope reminder

The complete game still requires true 3D exploration and exactly 63 individually discoverable ancient writings. The first 13 text passages are drafted; only those 13 are currently integrated as readable text. Writings 14–63 are not authored or playable yet. The first weapon/countermeasure mention is reserved for Writing 13; Writings 1–12 must remain free of weapon references or hints.

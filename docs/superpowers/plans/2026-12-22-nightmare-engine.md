# Nightmare Engine Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Build a Geometry Dash 2.2081 Android64 Geode mod containing one fair, replayable horror boss encounter inspired by the Seven Horrors story.

**Architecture:** Keep encounter timing and stage progression in a pure C++ controller with deterministic tests. Adapt that controller to the verified Geode PlayLayer lifecycle, then add rendering and nonverbal audio through SDK-confirmed Cocos/Geode APIs. The first attack must be telegraphed and survivable; effects must clean up on retry, exit, and level change.

**Tech Stack:** C++23, Geode 5.8.2, Geometry Dash 2.2081, CMake, GitHub Actions Android64 build, host-side C++ tests.

**Spec:** docs/superpowers/specs/2026-12-22-nightmare-engine-design.md

## Global Constraints

- Target game version is Geometry Dash 2.2081 on Android64.
- Geode SDK version is 5.8.2.
- Mod ID is latanyas.nightmare-engine; display name is Nightmare Engine.
- Work only on branch nightmare-engine-prototype; do not modify main.
- The Horror never speaks; audio cues are nonverbal glitch/ambience effects.
- Do not reveal or explain the seven-entity hierarchy.
- Attacks must have readable telegraphs and must not be unavoidable.
- Do not claim runtime gameplay verification without a real device/emulator run.
- Use only Geode/Cocos APIs verified against the installed SDK or authoritative version-matched docs.

## Review Focus

- Retry/death during an attack must clear timers, audio, and visual nodes; test reset during every encounter stage.
- Exiting a level while effects are active must not leave callbacks or nodes alive; test teardown after activation.
- Pause/resume and frame stalls must not cause an attack to skip its warning; test timing progression with large delta values.
- Repeated activation or duplicate PlayLayer callbacks must not create multiple controllers; test idempotent activation.
- Missing or disabled sound assets/settings must not crash the encounter; test audio-disabled behavior.

---

### Task 1: Replace mod identity and establish deterministic encounter core

**Files:**
- Modify: mod.json
- Modify: CMakeLists.txt
- Create: src/encounter/EncounterTypes.hpp
- Create: src/encounter/EncounterController.hpp
- Create: src/encounter/EncounterController.cpp
- Create: tests/encounter_tests.cpp
- Modify: .github/workflows/build.yml

**Interfaces:**
- EncounterStage enum: Signal, FirstContact, Collapse, Corruption, Hunt, Afterimage, Finished.
- EncounterEvent enum: None, ShowTelegraph, BeginAttack, EndAttack, StageChanged, EncounterFinished.
- EncounterSnapshot fields: stage, elapsedSeconds, stageElapsedSeconds, attackIndex, telegraphActive, attackActive, finished.
- EncounterController methods: start(uint32_t seed), update(float deltaSeconds), reset(), snapshot() const, consumeEvents().
- update returns a stable snapshot; consumeEvents returns and clears queued events.

- [ ] Step 1: Add host-side tests for stage progression, event order, deterministic seeded attack scheduling, reset from every stage, and delta-time clamping.
- [ ] Step 2: Run the test executable and verify the new tests fail because the controller does not exist.
- [ ] Step 3: Implement the pure controller with no Geode/Cocos dependencies. Keep timing deterministic and clamp one update delta to 0.1 seconds so pause/frame stalls cannot skip telegraphs.
- [ ] Step 4: Run host-side tests and verify all stage and reset assertions pass.
- [ ] Step 5: Update mod.json identity, project name, and workflow artifact name to Nightmare Engine; preserve the Android64 build target.
- [ ] Step 6: Run the Android64 CI build and verify the renamed manifest packages successfully.
- [ ] Step 7: Commit the encounter core and identity changes.

### Task 2: Integrate encounter lifecycle with Geometry Dash

**Files:**
- Create: src/encounter/EncounterLayer.hpp
- Create: src/encounter/EncounterLayer.cpp
- Modify: src/main.cpp

**Interfaces:**
- EncounterLayer owns one EncounterController and all encounter-owned Cocos nodes/actions/audio handles.
- EncounterLayer methods: activate(uint32_t seed), update(float deltaSeconds), cleanup(), isActive() const.
- The Geode PlayLayer hook is the sole owner of EncounterLayer; it creates at most one instance per gameplay layer and calls cleanup on death/retry/exit/destruction.

- [ ] Step 1: Inspect Geode 5.8.2 headers and version-matched examples for PlayLayer lifecycle hooks, scheduling, node ownership, and audio APIs. Record exact hook signatures and cleanup callbacks in code comments before implementation.
- [ ] Step 2: Add a compile-only integration test or minimal hook build using only verified signatures; confirm the unmodified encounter core still passes its host tests.
- [ ] Step 3: Implement one-time EncounterLayer activation and lifecycle cleanup. Do not add gameplay attacks yet.
- [ ] Step 4: Verify repeated activation is idempotent and cleanup can be called repeatedly without double-removal.
- [ ] Step 5: Build Android64 and inspect logs/artifact for hook or symbol errors.
- [ ] Step 6: Commit lifecycle integration.

### Task 3: Implement THE UNSEEN's first attack and horror presentation

**Files:**
- Create: src/encounter/HorrorPresentation.hpp
- Create: src/encounter/HorrorPresentation.cpp
- Create: resources/audio/README.md
- Modify: src/encounter/EncounterLayer.cpp
- Modify: src/encounter/EncounterController.cpp only if tests require an additional explicit event.

**Interfaces:**
- HorrorPresentation consumes EncounterSnapshot and EncounterEvent values; it does not own encounter timing.
- HorrorPresentation methods: create(cocos2d::CCNode* parent), update(const EncounterSnapshot&), handleEvent(EncounterEvent), cleanup(), setAudioEnabled(bool).
- Visual nodes and audio handles are owned by HorrorPresentation and removed/stopped in cleanup().

- [ ] Step 1: Add tests for telegraph timing and attack active/recovery windows: telegraph is visible before the active window, active window is finite, and the next attack cannot begin before recovery ends.
- [ ] Step 2: Run tests and verify the new attack assertions fail before the behavior is implemented.
- [ ] Step 3: Implement one attack pattern with a clear visual warning, a bounded active window, and a recovery period. Any collision/gameplay effect must use a verified game API; if no safe collision API is verified, ship it as a visual telegraph only and report that limitation.
- [ ] Step 4: Add sparse, partially obscured entity manifestations and staged arena corruption using verified Cocos nodes/actions. Avoid constant screen shake or unreadable visual noise.
- [ ] Step 5: Add optional nonverbal glitch audio only if a valid bundled asset and verified playback API are available. Missing/disabled audio must be harmless.
- [ ] Step 6: Test cleanup while the attack is telegraphing, active, and recovering; test audio-disabled behavior.
- [ ] Step 7: Build Android64 and commit the first presentation/attack slice.

### Task 4: Package, document, and verify the first playable milestone

**Files:**
- Modify: README.md
- Modify: .github/workflows/build.yml if artifact metadata needs adjustment
- Optional create: docs/testing/android-device-checklist.md

**Interfaces:**
- README documents installation, activation, controls/settings, limitations, and exact verification status.
- CI artifact name is Nightmare-Engine-Android64 and contains the generated .geode package.

- [ ] Step 1: Add a concise Android device test checklist covering install, launch, encounter activation, stage progression, attack telegraph, retry, exit, and audio/effects settings.
- [ ] Step 2: Trigger the Android64 workflow on nightmare-engine-prototype and inspect the full job result.
- [ ] Step 3: Download the artifact and confirm it is a non-empty .geode package with the Nightmare Engine manifest.
- [ ] Step 4: Run static checks and all host-side encounter tests; record exact results.
- [ ] Step 5: Update README with only verified features and explicitly label device gameplay as NOT VERIFIED until a real Android test is completed.
- [ ] Step 6: Commit final documentation and packaging changes.

## Execution Notes

- Work in short commits, one independently testable task at a time.
- If SDK inspection shows that a proposed gameplay hook or collision behavior is unsupported, stop and adjust the design rather than guessing.
- No live Geometry Dash runtime runner has been established; gameplay automation remains BLOCKED until a real device or emulator is available.
- The first milestone is complete only when the CI artifact is inspected and the remaining in-game verification gap is stated plainly.
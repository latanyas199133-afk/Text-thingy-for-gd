# Nightmare Engine: Seven Horrors Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Replace the text-protection prototype with a Geode Android64 horror encounter framework for Geometry Dash 2.2081, beginning with THE UNSEEN.

**Architecture:** Keep gameplay state in a small deterministic encounter controller independent of Cocos/Geode. Integrate it through lifecycle hooks only after verifying the exact SDK declarations. Keep visual presentation and cleanup separate from state transitions.

**Tech Stack:** C++23, Geode 5.8.2, Geometry Dash 2.2081 Android64, GitHub Actions.

**Spec:** docs/superpowers/specs/2026-12-22-seven-horrors-design.md

## Global Constraints

- Target game: Geometry Dash 2.2081.
- Target platform: Android64.
- Keep Geode 5.8.2 unless verified build evidence requires otherwise.
- All edits occur on branch nightmare-engine-seven-horrors; never modify main.
- The entity never speaks and the seven-type hierarchy remains hidden.
- Do not add a fake health bar or unverified collision/destruction mechanics.
- No runtime cloud services or external API keys.
- Report build and runtime verification separately.

## Review Focus

- Player death/restart while a phase timer is active must not leave callbacks or overlay nodes alive.
- Pausing or leaving a level must stop or clean up encounter effects.
- Re-entering a level must start from a clean Dormant state.
- Long frame deltas must not skip required phase ordering or create negative timers.
- Unsupported or unavailable visual/audio assets must degrade gracefully without crashing.

---

### Task 1: Verify SDK and CI baseline

**Files:**
- Inspect: mod.json, CMakeLists.txt, src/main.cpp, .github/workflows/build.yml
- Create: docs/superpowers/plans/2026-12-22-seven-horrors.md (this plan)

**Interfaces:**
- Establish exact PlayLayer lifecycle hook declarations from the Geode 5.8.2 / GD 2.2081 headers or official SDK examples before implementation.
- Confirm current build workflow behavior and whether branch pushes trigger it.

- [ ] Read repository build config and current source.
- [ ] Verify exact lifecycle hooks and Cocos node APIs from authoritative SDK declarations.
- [ ] Record available test/build commands and any missing runtime test environment.

### Task 2: Add deterministic encounter state machine

**Files:**
- Create: src/EncounterState.hpp
- Create: tests/encounter_state_tests.cpp (or the simplest supported test target)

**Interfaces:**
- enum class EncounterPhase { Dormant, Arrival, Stalking, AttackWarning, AttackActive, Corruption, Retreat, Ended }.
- EncounterState::reset() returns to Dormant and clears elapsed time / cycle count.
- EncounterState::update(float dt) advances deterministic phase timing and exposes the current phase.

- [ ] Write tests for initial state, ordered phase transitions, timer boundaries, large dt, and reset.
- [ ] Run tests and verify they fail before implementation.
- [ ] Implement the smallest deterministic state machine.
- [ ] Run tests and verify they pass.

### Task 3: Integrate the encounter into PlayLayer

**Files:**
- Modify: src/main.cpp
- Create: src/EncounterController.hpp
- Create: src/EncounterController.cpp

**Interfaces:**
- Controller owns EncounterState and all temporary overlay nodes/callbacks.
- Lifecycle hooks create one controller per active PlayLayer and clean it up on death/restart/exit using verified hook points.
- Visual effects must be cosmetic only until collision and attack semantics are proven.

- [ ] Add a failing test for controller cleanup/reset behavior where separable from engine objects.
- [ ] Implement verified PlayLayer lifecycle hooks using exact SDK signatures.
- [ ] Add staged, restrained corruption/telegraph visuals with safe cleanup.
- [ ] Ensure no fake boss HP bar is shown.
- [ ] Run available static/logic tests.

### Task 4: Rename metadata and document the mod

**Files:**
- Modify: mod.json
- Modify: CMakeLists.txt
- Modify: README.md
- Modify: .github/workflows/build.yml

**Interfaces:**
- Mod id: latanyas.nightmare-engine.
- Display name: Nightmare Engine.
- Project/library name: NightmareEngine.
- Android64 artifact name: Nightmare-Engine-Android64.

- [ ] Update metadata and project naming consistently.
- [ ] Update README with install/build notes, encounter canon rules, and explicit runtime-test status.
- [ ] Ensure CI runs on the feature branch and uploads the .geode artifact.

### Task 5: Build and verify

**Files:**
- No new files unless build failures require a focused fix.

- [ ] Trigger the Android64 GitHub Actions workflow on nightmare-engine-seven-horrors.
- [ ] Inspect the exact job logs and fix build errors with focused changes.
- [ ] Confirm the uploaded artifact is a .geode package.
- [ ] Inspect final diff and confirm main is unchanged.
- [ ] Report static checks, logic tests, CI build, and real-device gameplay status separately.
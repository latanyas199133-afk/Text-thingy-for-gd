# Nightmare Engine Implementation Plan

> Execute task-by-task. Do not begin implementation until this revised standalone-scene design and plan are approved.

**Goal:** Build a Geometry Dash 2.2081 Android64 Geode mod with a separate, opt-in horror arena that does not modify ordinary levels or save data.

**Architecture:** Dedicated main-menu button -> standalone custom scene -> in-memory encounter controller and scene-owned presentation -> return to normal menu. No PlayLayer hooks, no save-file writes, no account or level-data access.

**Tech Stack:** C++23, Geode 5.8.2, Geometry Dash 2.2081, CMake, Android64 GitHub Actions, host-side C++ tests.

**Spec:** docs/superpowers/specs/2026-12-22-nightmare-engine-design.md

## Non-negotiable safety constraints

- Work only on branch `nightmare-engine-prototype`; never modify `main`.
- Never read-modify-write, migrate, delete, or overwrite GD save/account/level data.
- Do not hook PlayLayer, normal level loading, retry, or ordinary gameplay.
- Encounter is opt-in only through the dedicated menu button.
- All encounter state is transient and held in memory.
- If the verified SDK route cannot isolate the scene safely, stop and report the blocker.
- Never claim device verification without a real device/emulator test.
- User should back up GD data before installing/testing any mod; do not promise zero risk.

## Review focus

- Repeated menu-button presses must not create stacked scenes/controllers.
- Closing during every stage must stop callbacks, audio, and remove scene-owned nodes.
- Transitioning back to the menu must leave the normal menu functional.
- Pause/resume and frame stalls must not skip attack telegraphs.
- Missing/disabled audio must not crash the scene.
- Static review must confirm no persistence/save-data code is introduced.

---

### Task 1: Replace mod identity and establish deterministic encounter core

**Files**
- Modify: mod.json
- Modify: CMakeLists.txt
- Create: src/encounter/EncounterTypes.hpp
- Create: src/encounter/EncounterController.hpp
- Create: src/encounter/EncounterController.cpp
- Create: tests/encounter_tests.cpp
- Modify: .github/workflows/build.yml

**Interfaces**
- EncounterStage: Signal, FirstContact, Collapse, Corruption, Hunt, Afterimage, Finished.
- EncounterEvent: None, ShowTelegraph, BeginAttack, EndAttack, StageChanged, EncounterFinished.
- EncounterSnapshot: stage, elapsedSeconds, stageElapsedSeconds, attackIndex, telegraphActive, attackActive, finished.
- EncounterController: start(seed), update(deltaSeconds), reset(), snapshot(), consumeEvents().

**Steps**
- [ ] Add host tests for stage progression, event order, seeded scheduling, reset, and delta-time clamping.
- [ ] Verify tests fail before implementation.
- [ ] Implement the pure C++ controller without Geode/Cocos dependencies.
- [ ] Run host tests and verify all assertions pass.
- [ ] Update manifest/project/workflow identity to Nightmare Engine while retaining Android64.
- [ ] Build Android64 and inspect the manifest/package.
- [ ] Commit this isolated core.

### Task 2: Add the opt-in menu entry and isolated scene

**Files**
- Create: src/encounter/NightmareScene.hpp
- Create: src/encounter/NightmareScene.cpp
- Create: src/ui/NightmareMenuButton.hpp
- Create: src/ui/NightmareMenuButton.cpp
- Modify: src/main.cpp

**Steps**
- [ ] Inspect Geode 5.8.2 headers/examples for the exact main-menu hook, button creation, scene transition, scene lifecycle, scheduling, and audio signatures. Record verified signatures before coding.
- [ ] Verify the chosen scene is independent of PlayLayer and normal level loading.
- [ ] Add the menu button, with a single-instance guard against duplicate launches.
- [ ] Implement scene open/close and return-to-menu behavior using verified APIs.
- [ ] Keep all scene state in memory; add no persistence calls.
- [ ] Add idempotent cleanup for scene exit/destruction.
- [ ] Build Android64 and inspect for hook/symbol errors.
- [ ] Commit the isolated entry/scene shell.

### Task 3: Implement the first Horror encounter

**Files**
- Create: src/encounter/HorrorPresentation.hpp
- Create: src/encounter/HorrorPresentation.cpp
- Modify: src/encounter/NightmareScene.cpp
- Optional: resources/audio/README.md

**Steps**
- [ ] Add tests for telegraph, active, and recovery windows.
- [ ] Implement one lane-targeted attack with a clear warning, bounded active window, recovery period, and stability loss only when the player remains in the warned lane.
- [ ] Implement the three-lane dodge interaction using LEFT/RIGHT buttons, a warning that identifies the target lane, and three points of signal stability. Do not hook ordinary GD gameplay to obtain player physics.
- [ ] Add sparse manifestations and staged arena corruption with verified Cocos APIs.
- [ ] Add optional nonverbal glitch audio only with a valid bundled asset and verified playback API.
- [ ] Verify audio-disabled/missing-asset behavior.
- [ ] Test cleanup while idle, telegraphing, attacking, recovering, and during scene close.
- [ ] Build Android64 and commit the encounter slice.

### Task 4: Package, document, and verify

**Files**
- Modify: README.md
- Optional create: docs/testing/android-device-checklist.md

**Steps**
- [ ] Document menu-button activation, scene controls, settings, limitations, and data-safety design.
- [ ] Explicitly state that no mod can guarantee zero risk and advise a backup before installation.
- [ ] Trigger Android64 CI on `nightmare-engine-prototype`.
- [ ] Inspect the complete CI result and download the artifact.
- [ ] Confirm it is a non-empty .geode with the correct manifest.
- [ ] Run all host tests and static checks.
- [ ] Review source for save/account/level-data writes and ordinary PlayLayer hooks.
- [ ] Mark device gameplay **NOT VERIFIED** until a real Android test is completed.
- [ ] Commit final docs and packaging changes.

## Execution notes

- Use short, testable commits.
- Stop rather than guess at Geode APIs.
- If a separate scene cannot be implemented without touching ordinary gameplay or persistence, report the blocker before changing architecture.
- A successful compile is not proof of in-game correctness.

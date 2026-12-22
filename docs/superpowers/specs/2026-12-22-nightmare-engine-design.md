# Nightmare Engine: The Seven Horrors — Design

**Date:** 2026-12-22  
**Status:** Architecture selected conditionally on preserving the user's Geometry Dash data.

## Intent

Build **Nightmare Engine**, a standalone horror experience launched from Geometry Dash's main menu, inspired by the user's One Piece horror story. It must not replace Geometry Dash, auto-start in ordinary levels, or alter the user's existing levels, account, or save data.

## Safety and data-preservation requirements

These are release-blocking requirements:
- Do not write to, migrate, delete, or overwrite Geometry Dash save files, account data, level data, or progress.
- Do not hook ordinary level loading or inject the encounter into normal PlayLayer sessions.
- Launch the horror experience only after the player deliberately presses a dedicated **Nightmare Engine** menu button.
- Keep all encounter state in memory and discard it when the custom scene closes.
- Do not request account credentials, network permissions, or external services.
- Keep repository work on `nightmare-engine-prototype`; leave `main` untouched.
- Provide an honest warning that no third-party mod can promise zero risk. Recommend backing up Geometry Dash data before installing any mod or testing a new build.
- If safe scene isolation cannot be achieved with verified Geode APIs, stop rather than falling back to modifying normal saves or gameplay.

## Player experience

The main menu gains one clearly labeled Nightmare Engine button. Pressing it opens a separate, self-contained horror arena. Closing or completing the encounter returns to the normal Geometry Dash menu. Existing levels remain unchanged and are never used as the encounter host.

The first encounter is an unnamed/partially obscured Horror. Environmental glitches precede its appearance. It manifests in fragments, vanishes and reappears unpredictably, and progressively corrupts the arena. It never speaks; audio is limited to nonverbal glitch bursts, corrupted ambience, low impacts, and silence. Do not reveal or explain the seven-entity hierarchy.

Encounter stages:
1. **The Signal** — subtle visual/audio corruption.
2. **First Contact** — brief manifestations and the first readable attack.
3. **Collapse** — arena damage and stronger attack patterns.
4. **Corruption** — visual instability and behavior changes.
5. **The Hunt** — aggressive pursuit with short, tense attack windows.
6. **Afterimage** — the entity disappears without a neat explanation.

Attacks must have readable tells and be learnable, fair, and survivable. The first prototype uses three abstract lanes with LEFT/RIGHT movement controls: the warning names the target lane before the strike. The player has three points of signal stability. Randomness may vary timing and presentation, never create unavoidable hits.

## Goals

- Ship a Geode mod for Geometry Dash **2.2081 Android64**.
- Use Geode 5.8.2, C++23, and CMake.
- Add a dedicated main-menu entry that opens a separate custom scene.
- Implement one complete horror encounter as the first vertical slice.
- Keep encounter state local and transient; no save-data dependency.
- Produce a downloadable .geode artifact through CI once the build succeeds.
- Distinguish compile/test success from actual in-game/device verification.

## Non-goals for the first milestone

- Recreating the entire One Piece story or revealing the hierarchy.
- Implementing all seven Horrors.
- Replacing Geometry Dash's main menu or ordinary gameplay.
- Editing or generating permanent user levels.
- Writing to Geometry Dash save/account data.
- Claiming physical destruction or full player physics until verified APIs and a safe standalone-scene implementation exist.

## Technical approach

Use a dedicated menu button and a standalone custom scene. Do not attach encounter logic to PlayLayer and do not intercept normal level launches. Inspect Geode 5.8.2 headers and version-matched examples for the exact menu hook, scene creation, transitions, node ownership, scheduling, and audio APIs. Record verified signatures before implementing them.

The standalone scene should own its controller, visuals, audio handles, and transient state. It must clean up all callbacks, nodes, and audio on close, scene transition, or destruction. The first interaction model is a three-lane dodge arena controlled by LEFT/RIGHT buttons, deliberately independent of normal Geometry Dash player physics. This keeps the encounter self-contained rather than secretly modifying normal levels.

## Builder-owned implementation decisions

- Mod ID: `latanyas.nightmare-engine`.
- Display name: Nightmare Engine.
- First Horror's internal working label may be **THE UNSEEN**; avoid presenting lore explanations to the player.
- Deterministic timing and seeded variation.
- Settings to disable intense effects and audio.
- No save-file APIs or persistence code in the encounter.
- Keep controller logic independent from rendering and Geode hooks.
- Preserve old project history and main branch.

## Acceptance criteria

- Android64 CI produces a non-empty .geode package with the new manifest.
- Main menu contains a dedicated Nightmare Engine button.
- Normal Geometry Dash level launch/play/retry flows are not hooked or altered by the mod.
- Encounter opens only by explicit button press and closes back to the normal menu.
- Source inspection confirms no save/account/level-data writes or migration.
- Deterministic tests cover stage order, transitions, attack scheduling, reset, and cleanup.
- All scene-owned callbacks, nodes, and audio stop on close/transition.
- Actual Android gameplay is marked **NOT VERIFIED** until tested on a real device.
- Release notes tell the user to back up their data before testing any mod.

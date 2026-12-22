# Nightmare Engine: The Seven Horrors — Design

Date: 2026-12-22
Status: User asked to build; implementation choices below are assistant defaults.

## Intent

Replace the abandoned GD Text Protector behavior with a Geometry Dash horror encounter mod inspired by the user's original One Piece Seven Horrors story. The first deliverable is a playable-feeling prototype centered on one unknown entity, while preserving the story's mystery and the existing repository history.

## Player experience

The first encounter is titled **THE UNSEEN**. It should feel like something has entered an ordinary Geometry Dash level and is gradually corrupting it:
- It never speaks or displays dialogue.
- Communication is limited to unsettling glitch-like audio effects, only if a local, redistributable sound asset can be supplied safely; otherwise audio is a later asset task.
- The seven-type hierarchy is not explained or exposed in menus.
- Visual cues escalate gradually: brief corruption, partial silhouette glimpses, attack warnings, then more severe arena distortion.
- The entity may vanish between attacks so players cannot assume the encounter is over.

## First implementation slice

Build a Geode Android64 mod for Geometry Dash 2.2081 that:
1. Renames the mod to Nightmare Engine and updates its metadata/documentation.
2. Adds a small encounter controller with explicit phases: Dormant, Arrival, Stalking, AttackWarning, AttackActive, Corruption, Retreat, and Ended.
3. Hooks the verified gameplay lifecycle only after confirming exact Geode/Geometry Dash declarations.
4. Adds a restrained in-level HUD/visual overlay. Do not show a fake boss health bar; add one only when a real damage/interaction model exists.
5. Uses deterministic timers and reset-safe cleanup so death, restart, pause, and level exit do not leave stale nodes or scheduled callbacks.
6. Starts with visual warnings and scripted stalking/corruption. Add damaging attacks and world geometry destruction only after a verified, safe collision/level-object approach exists.
7. Includes deterministic tests for phase transitions, timer boundaries, cleanup/reset, and attack telegraph ordering where the repo's test setup permits.
8. Builds an Android64 .geode artifact through GitHub Actions.

## Seven Horrors canon constraints

- Seven entity types exist, but their names, ranks, powers, and full hierarchy remain undisclosed to the player.
- The first encounter must not teach the player the complete hierarchy.
- The entity does not speak. No voiced lines, subtitles, or conversational text.
- Glitch sounds are effects, not language.
- Silence and uncertainty are part of the horror; constant jump scares are not the goal.

## Approaches considered

1. **Pure visual overlay / scripted sequence** — safest and easiest to validate, but risks feeling like a cosmetic filter rather than a boss encounter.
2. **Full custom boss arena and collision system** — potentially richest gameplay, but requires substantial verified game-object, collision, and editor integration and is too risky for the first slice.
3. **Lifecycle-driven encounter framework with staged visual telegraphs, deterministic phases, and incremental verified attacks** — selected. It creates a working foundation without pretending unverified collision behavior exists, and allows real attacks/destruction to be added in tested increments.

## Constraints

- Target game: Geometry Dash 2.2081.
- Target platform: Android64.
- Mod framework: Geode; retain the repository's existing Geode 5.8.2 configuration unless build evidence requires a change.
- Preserve main; all work occurs on nightmare-engine-seven-horrors.
- No cloud services, network listeners, or external API keys at runtime.
- Do not ship copyrighted One Piece art, audio, or character assets. The story is inspiration; entity visuals and effects should be original.
- No claim of in-game verification without a real Android Geometry Dash test.

## Non-goals for the first slice

- Revealing all seven entity types or their hierarchy.
- Recreating One Piece characters or scenes.
- A full general-purpose boss editor/framework.
- Destructive edits to the user's level data.
- Claiming a complete boss fight before attacks and collision are implemented and tested.

## Success criteria

- A clean Android64 Geode build produces a downloadable .geode artifact.
- No stale hooks/nodes remain after death, restart, pause, and exit, to the extent automated validation can establish.
- The first encounter has a coherent arrival → stalking → warning → attack/corruption → retreat loop.
- The story's mystery and no-dialogue rules are preserved.
- Runtime behavior remains explicitly marked unverified until the user tests it on their device.
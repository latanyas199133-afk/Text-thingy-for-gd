# Nightmare Engine: The Seven Horrors — Design

**Date:** 2026-12-22  
**Status:** Approved to proceed by the user's instruction to make the project; implementation decisions below are builder-owned defaults.

## Intent

Replace the abandoned GD Text Protector mod with **Nightmare Engine**, a horror-focused Geometry Dash boss-fight mod inspired by the user's One Piece horror story. The mod should make a Geometry Dash level feel like an encounter with something that does not belong in the game: entities never speak, communicate through unsettling glitch audio, appear unpredictably, and progressively corrupt or destroy the arena.

The first milestone is one coherent, playable encounter that establishes the Seven Horrors atmosphere. It must not reveal the full hierarchy or explain the creatures.

## Player experience

The first encounter is an unnamed/partially obscured Horror. The player notices environmental glitches before seeing the entity. It appears in fragments, vanishes, reappears in impossible positions, and attacks while the arena visibly deteriorates. Audio is nonverbal: glitch bursts, corrupted ambience, low impacts, and silence. No creature dialogue or explanatory lore.

The encounter is paced in escalating stages:
1. **The Signal** — subtle visual/audio corruption; no clear entity reveal.
2. **First Contact** — the entity manifests briefly and begins attacking.
3. **Collapse** — arena damage and stronger attack patterns begin.
4. **Corruption** — visuals and timing become less reliable; the entity changes behavior.
5. **The Hunt** — aggressive pursuit and short, tense attack windows.
6. **Afterimage** — the entity disappears without a neat explanation; the player is left uncertain whether it is gone.

The player should be able to recognize and learn attack tells. Randomness may vary timing and presentation, but attacks must remain fair and survivable. No cheap, unavoidable hits.

## Goals

- Ship a Geode mod for Geometry Dash **2.2081 Android64**.
- Preserve the existing repository history and keep work on branch **nightmare-engine-prototype**, not main.
- Replace the old Text Protector identity and behavior with Nightmare Engine.
- Establish a reusable boss encounter/state framework, then implement the first Horror encounter.
- Deliver a downloadable .geode artifact from CI once the build succeeds.
- Keep all core behavior local; no account, API token, or cloud service required.
- Distinguish build success and automated logic checks from actual in-game/device verification.

## Non-goals for the first milestone

- Recreating the entire One Piece story or revealing the seven-entity hierarchy.
- Implementing all seven Horrors.
- A general-purpose editor or boss-authoring UI.
- Requiring external audio/image services at runtime.
- Claiming fully destructive geometry or combat collision until verified against the target game's actual APIs.

## Anti-goals

- The creature must never speak.
- The hierarchy must not be explained to the player.
- No unavoidable attacks, arbitrary spike spam, or difficulty based only on adding hazards.
- No fake progress claims: a successful compile is not proof of an in-game playable encounter.

## Constraints

- Existing project: Geode 5.8.2, Geometry Dash Android 2.2081, C++23, CMake, Android64 GitHub Actions workflow.
- Existing source is a small CCTextInputNode text-protection hook; it is not a boss framework.
- No confirmed Android emulator/device gameplay runner is available in this workflow. In-game verification is therefore blocked until a real device test is performed.
- Use only Geode/Cocos APIs verified against the installed SDK or authoritative version-matched documentation. Do not invent hook signatures, object IDs, or collision semantics.
- Keep the old main branch unchanged.

## Approaches considered

1. **In-level boss encounter integrated with Geometry Dash gameplay (recommended).** Hook the real gameplay layer, run a deterministic encounter state machine, and render the Horror/arena effects in the level. This best matches the user's request for a Geometry Dash boss fight and can grow into the framework. It requires careful SDK verification and a small first slice.
2. **Standalone custom menu/scene encounter.** Easier to isolate and test, but it feels less like a real Geometry Dash level and does not prove gameplay integration. Keep only as a fallback if the game APIs make safe in-level integration infeasible.
3. **Visual-only overlay with no attack/gameplay relationship.** Fastest, but would be a misleading prototype rather than a boss fight. Reject as the shipped milestone.

The user gave the creative and technical direction and said to make the project; the recommended approach is therefore the in-level encounter, with a documented fallback only if verified SDK constraints require it.

## Builder-owned implementation decisions

- Mod ID: latanyas.nightmare-engine.
- Display name: Nightmare Engine.
- First encounter title: **THE UNSEEN** may be used as an internal working name, but the player-facing experience should not reveal lore or hierarchy.
- Build the smallest complete vertical slice: encounter activation, state progression, readable attack telegraphs, at least one survivable attack pattern, staged corruption/destruction visuals, nonverbal audio cues, clean reset on death/retry/exit, and settings to disable intense effects/audio.
- Prefer deterministic timing and seeded variation over unconstrained randomness.
- Keep encounter logic separate from rendering/audio hooks so more Horrors can be added later.
- If the first milestone cannot safely alter real collision geometry, use verified gameplay-aware attacks and communicate that limitation rather than pretending the arena is physically destroyed.

## Acceptance criteria

- Android64 CI produces a .geode package successfully.
- Manifest identifies the mod as Nightmare Engine and targets GD 2.2081.
- No Text Protector hooks or descriptions remain in the shipped mod.
- Encounter state machine has deterministic tests for stage order, transitions, reset behavior, and attack scheduling.
- At least one complete attack has a telegraph, active window, recovery window, and fair failure/survival behavior.
- Visual/audio effects are lifecycle-safe and do not persist after retry, exit, or level change.
- Actual Geometry Dash Android gameplay is marked **NOT VERIFIED** until the user tests the artifact on device.
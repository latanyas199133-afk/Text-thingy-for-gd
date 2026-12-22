# Nightmare Engine

An opt-in Geometry Dash horror mod inspired by the user's **Seven Horrors** story.

## Current installed prototype (v0.1.0)

- Adds a dedicated **NIGHTMARE ENGINE** button to the main menu.
- Opens a separate, self-contained horror arena; it does not launch or edit a user level.
- Runs a deterministic encounter timeline with six escalating stages.
- Provides a three-lane dodge encounter using **LEFT** and **RIGHT** controls.
- Includes three points of signal stability.
- The current visual is a placeholder and the gameplay is an early prototype. It is not yet the mystery adventure described in the new chapter direction.

## Next development direction: mystery-first adventure

The next vertical slice is being redesigned around the question **“Why are these things coming after the crew?”** Survival will support the investigation rather than replace it.

Planned chapter loop:
1. Explore a location and inspect points of interest.
2. Collect ambiguous evidence and record observations.
3. Compare clues to form and revise tentative deductions.
4. Encounter the first Horror through a glitching, nonverbal manifestation.
5. Escape with new evidence but without a complete explanation.

Story guardrails:
- Seven Horrors exist, but their hierarchy and full identities stay hidden early.
- The first Horror encountered directly after Luffy is the weakest, but the characters do not automatically know this.
- The Horrors never speak; only nonverbal glitch sounds and environmental effects convey their presence.
- Shanks and Blackbeard are not assumed to be safe.
- Robin does not magically know the entities, their hierarchy, or their motive.
- The reason for the pursuit must remain a mystery until the story earns the answer.

The approved chapter design is in `docs/superpowers/specs/2026-12-22-mystery-first-chapter.md`. This document is a design target, not a claim that the new gameplay is already implemented.

## Data-safety design

Nightmare Engine is intentionally isolated from ordinary gameplay:
- It does not hook `PlayLayer`, normal level loading, or retry flows.
- Encounter state is transient and held in memory only.
- It does not intentionally read, write, migrate, or delete Geometry Dash save files, account data, or user levels.
- Development stays on `nightmare-engine-prototype`; the existing `main` branch is preserved.

**Important:** No third-party mod can guarantee zero risk. Keep a backup before installing or testing any mod. A passing host test or Android compile does not prove physical-device behavior.

## Build target

- Geometry Dash Android 2.2081
- Geode 5.8.2
- Android64
- C++23 / CMake

GitHub Actions runs host-side tests, static safety checks, and builds the Android64 `.geode` package.

## Current limitations

The installed prototype still uses a simple three-lane dodge scene and a question-mark visual placeholder. The mystery investigation is only an early foundation: ancient writings are treated as separate fragments, and all fragments are required before the notebook can connect the larger account. The complete explorable chapter, glitch creature redesign, richer environments, and varied escape gameplay are not implemented yet. Do not treat the design document as a playable update.

## Testing

Host-side controller tests cover deterministic progression, delta-time clamping, stage reset, full stage completion, and telegraph -> attack -> recovery order. Device gameplay remains unverified until tested on Android.

## Intended full-game direction

- The target experience is true 3D exploration, with ancient writings discovered in-world.
- The complete mystery contains exactly 63 distinct ancient writings. The notebook tracks each separately, and the full account cannot be connected until all 63 have been discovered. Each adds a different piece to a larger account that players reconstruct over time.
- The current prototype is still a 2D Cocos2d scene; true 3D rendering and world exploration are not implemented yet. The 63-entry collection and world architecture must be designed and validated before claiming these features are playable.

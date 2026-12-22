# Nightmare Engine — Mystery-First Chapter 1

**Status:** Direction approved by the user; implementation target for the next playable slice.

## Core premise

Nightmare Engine adapts the user's One Piece horror story as a mystery-horror adventure. The player is not simply clearing a sequence of monster fights. The central question is:

**Why are these things coming after the crew?**

Survival creates pressure; investigation moves the story forward. A chapter should leave the player with a stronger question, not hand them the final explanation.

## Canon guardrails

- There are seven Horrors. Do not introduce them as seven ordinary boss levels or reveal their full hierarchy early.
- The first Horror encountered directly after Luffy is the weakest of the seven. This fact is not automatically known to the Straw Hats or the player.
- The Horrors do not speak. Their presence is conveyed through visuals, environmental changes, silence, and nonverbal glitch sounds only.
- They can teleport and behave unpredictably; encounters should feel uncanny rather than like predictable arena duels.
- Shanks and Blackbeard are not assumed to be safe from them.
- The Straw Hats do not understand the hierarchy at this point. Robin must not become an instant exposition device or magically identify the entities.
- Keep the reason for the pursuit unresolved until the story earns an answer. Do not invent a definitive motive, origin, or complete lore explanation.

## Chapter 1: The unanswered trace

The first playable chapter should be a compact investigation with one dangerous encounter, not a boss gauntlet.

### Gameplay loop

1. **Explore:** move through a story location and inspect points of interest.
2. **Read:** discover ancient inscriptions and writings. Every clue in the game must be a piece of ancient writing—never footprints, objects, recordings, or ordinary environmental evidence.
3. **Connect:** compare passages from different ancient writings in a journal; the player makes tentative deductions.
4. **React:** the first Horror appears, disappears, and disrupts the environment. Its attack is a consequence of being in its presence, not the whole objective.
5. **Escape with a question:** finish the chapter with new evidence and a more specific mystery, not a solved origin story.

### Ancient-writing design rules

- The only clues are ancient writings: carved tablets, inscriptions, scrolls, or other clearly ancient written records. No physical-object clues, footprints, compass anomalies, audio recordings, or modern documents.\n- The very first writing the player finds tells a mysterious story about the things. It should feel like an old account of a terrifying encounter, not a lore encyclopedia.\n- The first account may describe what a witness saw and what happened, but must not explain why the Horrors are coming after the crew or reveal their complete origin, identities, or hierarchy.
- Later writings should add fragments, contradictions, and context to the first story. Each passage should support more than one interpretation until corroborated.
- Distinguish observation from interpretation in the journal.
- A wrong theory should not silently become canon; let the player revise deductions.
- Clues should connect across chapters. Avoid disposable collectibles that only award points.
- Do not state that a character knows something they have not actually learned in the story.

### First-chapter content boundary

Use only ancient written accounts and leave their meaning and cause unknown. Do not reveal the other six Horrors, rank them in dialogue, explain why Luffy is targeted, or provide a definitive answer for why the pursuit began. The first Horror's identity and motive remain obscured.

## Encounter design

The first Horror should be visually recognizable as a disturbing, glitching presence rather than a punctuation mark or generic placeholder. Build its appearance from layered distorted fragments, unstable silhouette, brief displacement/teleport cuts, and environmental interference. It never speaks. Avoid a constant visible monster; absence and interrupted sightings are part of the tension.

Gameplay should vary between exploration, inspection, clue comparison, evasion, and escape. Do not reduce the experience to repeatedly pressing left and right. If an attack has a warning, it must be readable and fair; unpredictability belongs in where/when the entity manifests, not unavoidable damage.

## Technical and safety boundaries

- Keep the experience opt-in from the dedicated main-menu button.
- Keep it in a separate custom scene; do not hook normal level loading, PlayLayer, retry, or player physics.
- Keep investigation and encounter state transient in memory for this first slice.
- Do not read, write, migrate, or delete Geometry Dash saves, account data, or user levels.
- Keep work on `nightmare-engine-prototype`; do not change `main`.
- A passing host test/build is not proof of Android gameplay. Mark device testing honestly until performed.

## Acceptance criteria for the next vertical slice

- The player can explore and read at least three distinct ancient writings.\n- The first ancient writing tells a mysterious story about the things, without explaining their motive or origin.
- The journal distinguishes what the ancient text literally says from what the player only hypothesizes.
- At least one deduction requires comparing two ancient writings; it does not reveal the ultimate reason for the pursuit.
- The first Horror's manifestation is visibly glitch-based and contains no question-mark placeholder.
- The chapter includes a meaningful evasion/escape sequence, not only lane switching.
- The ending advances the mystery without revealing the seven-Horror hierarchy or final motive.
- Host tests cover clue discovery, duplicate inspection, deduction prerequisites, journal state, and reset.
- Android64 CI and static save-safety checks pass before a new package is offered.

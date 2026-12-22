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

## World and collection scale

- The intended game is a true 3D exploration adventure, not a flat 2D menu or lane-dodging scene. The player should navigate explorable 3D spaces, approach ancient inscriptions in the environment, and inspect them in-world.
- The full mystery contains exactly **63 distinct ancient writings** to discover. These are distributed throughout the adventure; do not arbitrarily assign their locations, chapter groupings, or story order without designing the narrative structure.
- Each writing contributes a distinct piece of the larger account. The first is only an opening fragment. Later writings add missing events, context, contradictions, and connections. The complete account must be reconstructed gradually from the collection, not handed over after the first few finds.
- Track discovery for all 63 writings individually. The collection/journal should show which writings have been found and preserve their order/relationships without revealing undiscovered text.
- The current Cocos2d/Geode prototype is a 2D scene and is not yet a 3D game. Do not describe it as 3D or claim that true 3D exploration is implemented. Before implementing the 3D world, choose and validate a rendering/world architecture compatible with the target Android64 Geode environment; if true 3D cannot be supported safely in the current architecture, explain the limitation rather than faking it with a perspective label.

## The weapon mystery — delayed reveal

- The larger account includes a weapon that is capable of defeating the Horrors. Its existence is a major revelation, not an early-game tool or an immediate solution.
- **Writings 1–12 must not mention the weapon at all**—not by name, description, metaphor, symbol, or indirect hint that clearly points to it.
- **Writing 13 is the earliest permitted mention.** It may introduce only an incomplete, mysterious reference that suggests something can oppose or defeat the things; it must not provide a complete blueprint, location, origin, or instructions.
- Writings 14–63 may gradually add distinct information about the weapon, but the reveal must be paced across separate discoveries. Do not dump its identity, capabilities, history, and whereabouts into one passage.
- The weapon is part of the ancient written account and must be learned about only through the 63 ancient writings. It is not a separate clue category or a modern collectible.
- Learning that such a weapon exists does **not** explain why the Horrors pursue the crew, reveal their origin, or make the Horrors suddenly easy to defeat.
- Do not decide the weapon's final name, appearance, construction, location, or exact mechanics until those story details are deliberately designed. Preserve the mystery rather than filling gaps with arbitrary lore.

## Chapter 1: The unanswered trace

The first playable chapter should be a compact investigation with one dangerous encounter, not a boss gauntlet.

### Gameplay loop

1. **Explore:** move through a story location and inspect points of interest.
2. **Read:** discover ancient inscriptions and writings. Every clue in the game must be a piece of ancient writing—never footprints, objects, recordings, or ordinary environmental evidence.
3. **Connect:** compare passages from different ancient writings in a journal; the player makes tentative deductions.
4. **React:** the first Horror appears, disappears, and disrupts the environment. Its attack is a consequence of being in its presence, not the whole objective.
5. **Escape with a question:** finish the chapter with new evidence and a more specific mystery, not a solved origin story.

### Ancient-writing design rules

- The only clues are ancient writings: carved tablets, inscriptions, scrolls, or other clearly ancient written records. No physical-object clues, footprints, compass anomalies, audio recordings, or modern documents.\n- The very first writing the player finds is only the opening fragment of a much larger ancient story about the things. It must be incomplete: it raises questions and withholds crucial events and context. The player must find additional ancient writings and connect their fragments to reconstruct the account.\n- The first account may describe what a witness saw and what happened, but must not explain why the Horrors are coming after the crew or reveal their complete origin, identities, or hierarchy.
- Every later writing adds a distinct missing piece—new events, context, or a contradiction that changes how earlier passages are understood. The writings must connect into one larger account; they must not merely repeat the first fragment. The player cannot reconstruct the full account from the first writing alone.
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

- The full adventure has exactly 63 individually discoverable ancient writings, each contributing a distinct piece of one larger story. The first playable slice may expose only a small subset, but the underlying collection model must support all 63.\n- The first ancient writing tells a mysterious story about the things, without explaining their motive or origin.
- The journal keeps each writing as a separate fragment, distinguishes what the text literally says from player hypotheses, and lets the player connect fragments into a larger account only after finding the required writings.
- The player must gradually find and connect the 63 ancient writings to reconstruct the larger account; the first writing alone cannot unlock the story connection, and even reconstructed sections do not reveal the ultimate reason for the pursuit.
- The first Horror's manifestation is visibly glitch-based and contains no question-mark placeholder.
- The chapter includes a meaningful evasion/escape sequence, not only lane switching.
- The ending advances the mystery without revealing the seven-Horror hierarchy or final motive.
- Host tests cover clue discovery, duplicate inspection, deduction prerequisites, journal state, and reset.
- Android64 CI and static save-safety checks pass before a new package is offered.

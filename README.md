# Nightmare Engine

An opt-in Geometry Dash horror mod inspired by the user's **Seven Horrors** story.

## Current prototype

- Adds a dedicated **NIGHTMARE ENGINE** button to the main menu.
- Opens a separate, self-contained horror arena; it does not launch or edit a user level.
- Runs a deterministic encounter timeline with six escalating stages.
- Provides a three-lane dodge encounter: use **LEFT** and **RIGHT** to escape the lane named by the Horror's warning.
- Includes three points of signal stability; being struck costs one point.
- Shows a pulsing, incomplete silhouette. The Horror never speaks.
- Returns to the normal menu through the in-scene RETURN button.

## Data-safety design

Nightmare Engine is intentionally isolated from ordinary gameplay:
- It does not hook `PlayLayer`, normal level loading, or retry flows.
- Encounter state is transient and held in memory only.
- It does not intentionally read, write, migrate, or delete Geometry Dash save files, account data, or user levels.
- The project is developed on `nightmare-engine-prototype`; the existing `main` branch is preserved.

**Important:** No third-party mod can guarantee zero risk. Back up your Geometry Dash data before installing or testing any mod. The prototype has not yet been verified on a physical Android device.

## Build target

- Geometry Dash Android 2.2081
- Geode 5.8.2
- Android64
- C++23 / CMake

GitHub Actions runs host-side encounter tests and builds the Android64 `.geode` package.

## Current limitations

This is an early prototype, not a finished boss fight. The arena currently uses an abstract three-lane dodge mechanic rather than Geometry Dash's actual player physics. The Horror is represented by a minimal silhouette mark. Original glitch audio, detailed boss animation, richer arena destruction, settings, and physical-device gameplay verification remain to be implemented and tested.

## Testing

The host-side controller tests cover:
- deterministic seeded progression;
- delta-time clamping;
- reset from every encounter stage;
- full stage completion;
- telegraph -> attack -> recovery event order.

A passing host test or Android compile does not prove in-game behavior. Device testing is required before calling the mod playable.

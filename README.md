# GD Text Protector

A Geode mod prototype for Geometry Dash **2.2081 on Android64**.

## Goal

Protect text typed into Geometry Dash fields from the reported Android keyboard/autocorrect failure where a multi-word message is unexpectedly replaced by a single corrected word.

The first prototype watches `CCTextInputNode::textChanged`, keeps the latest non-empty text for each input node, and restores it when the current value suddenly collapses from a multi-word message to one much shorter word.

## Build

GitHub Actions builds the Android64 target using the Geode SDK version in `mod.json`. Run the workflow from the **Actions** tab or push a commit to `main`. The resulting `.geode` file is uploaded as an Actions artifact.

## Important testing note

This is an initial recovery prototype, not a verified fix yet. It needs a successful Android64 build and real-device testing against the exact keyboard behavior. The recovery heuristic may need adjustment to avoid restoring text after an intentional full-message replacement. It does not change Android keyboard settings.

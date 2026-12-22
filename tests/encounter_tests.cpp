#include "encounter/EncounterController.hpp"
#include "encounter/SceneLifecycle.hpp"
#include "encounter/MysteryNotebook.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

using nightmare::EncounterController;
using nightmare::EncounterEvent;
using nightmare::EncounterStage;

int main() {
    // Only one arena may be open at a time; closing permits a fresh open.
    assert(nightmare::SceneLifecycle::tryOpen());
    assert(!nightmare::SceneLifecycle::tryOpen());
    nightmare::SceneLifecycle::markClosed();
    assert(nightmare::SceneLifecycle::tryOpen());
    nightmare::SceneLifecycle::markClosed();

    // Return is idempotent; a failed transition can be retried safely.
    nightmare::SceneLifecycle firstScene;
    assert(!firstScene.isLeaving());
    assert(firstScene.beginLeaving());
    assert(firstScene.isLeaving());
    assert(!firstScene.beginLeaving());
    firstScene.cancelLeaving();
    assert(!firstScene.isLeaving());
    assert(firstScene.beginLeaving());
    assert(!firstScene.beginLeaving());

    // Exit guards belong to each scene instance.
    nightmare::SceneLifecycle secondScene;
    assert(secondScene.beginLeaving());
    assert(firstScene.isLeaving());
    assert(secondScene.isLeaving());

    EncounterController first;
    EncounterController second;
    first.start(12345u);
    second.start(12345u);

    assert(first.snapshot().stage == EncounterStage::Signal);
    assert(!first.snapshot().finished);

    // Same seed and frame timeline must produce the same events and state.
    for (int i = 0; i < 600; ++i) {
        first.update(1.0f / 60.0f);
        second.update(1.0f / 60.0f);
        assert(first.snapshot().stage == second.snapshot().stage);
        assert(first.snapshot().attackIndex == second.snapshot().attackIndex);
        assert(first.snapshot().telegraphActive == second.snapshot().telegraphActive);
        assert(first.snapshot().attackActive == second.snapshot().attackActive);
        assert(first.consumeEvents() == second.consumeEvents());
    }

    // Large frame stalls are clamped so warning windows cannot be skipped.
    EncounterController clamped;
    clamped.start(1u);
    clamped.update(1000.0f);
    assert(clamped.snapshot().elapsedSeconds <= 0.1001f);

    // Invalid and negative frame deltas must not mutate controller time or state.
    EncounterController invalidDeltas;
    invalidDeltas.start(9u);
    invalidDeltas.update(std::numeric_limits<float>::quiet_NaN());
    invalidDeltas.update(std::numeric_limits<float>::infinity());
    invalidDeltas.update(-1.0f);
    assert(invalidDeltas.snapshot().elapsedSeconds == 0.0f);
    assert(invalidDeltas.snapshot().stageElapsedSeconds == 0.0f);
    assert(invalidDeltas.snapshot().attackIndex == 0);
    assert(invalidDeltas.consumeEvents().empty());

    // Reset clears all transient encounter state and queued events.
    clamped.reset();
    const auto reset = clamped.snapshot();
    assert(reset.stage == EncounterStage::Signal);
    assert(reset.elapsedSeconds == 0.0f);
    assert(reset.stageElapsedSeconds == 0.0f);
    assert(reset.attackIndex == 0);
    assert(!reset.telegraphActive);
    assert(!reset.attackActive);
    assert(!reset.finished);
    assert(clamped.consumeEvents().empty());

    // Starting a new run after progress must clear all prior controller state.
    EncounterController restarted;
    restarted.start(123u);
    for (int i = 0; i < 250; ++i) restarted.update(0.1f);
    assert(restarted.snapshot().elapsedSeconds > 0.0f);
    restarted.start(123u);
    assert(restarted.snapshot().stage == EncounterStage::Signal);
    assert(restarted.snapshot().elapsedSeconds == 0.0f);
    assert(restarted.snapshot().stageElapsedSeconds == 0.0f);
    assert(restarted.snapshot().attackIndex == 0);
    assert(!restarted.snapshot().telegraphActive);
    assert(!restarted.snapshot().attackActive);
    assert(restarted.consumeEvents().empty());

    // Attack phases must be mutually exclusive and progress in order.
    EncounterController phaseChecks;
    phaseChecks.start(0xBEEFu);
    bool reachedTelegraph = false;
    for (int i = 0; i < 2000 && !reachedTelegraph; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedTelegraph = state.telegraphActive;
    }
    assert(reachedTelegraph);
    const auto telegraphStart = phaseChecks.snapshot();
    phaseChecks.update(std::numeric_limits<float>::quiet_NaN());
    assert(phaseChecks.snapshot().telegraphActive);
    assert(phaseChecks.snapshot().attackIndex == telegraphStart.attackIndex);

    bool reachedAttack = false;
    for (int i = 0; i < 40 && !reachedAttack; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedAttack = state.attackActive;
    }
    assert(reachedAttack);
    assert(phaseChecks.snapshot().attackIndex == telegraphStart.attackIndex + 1u);

    bool reachedRecovery = false;
    for (int i = 0; i < 30 && !reachedRecovery; ++i) {
        phaseChecks.update(0.05f);
        const auto state = phaseChecks.snapshot();
        assert(!(state.telegraphActive && state.attackActive));
        reachedRecovery = !state.attackActive && !state.telegraphActive;
    }
    assert(reachedRecovery);

    // Event consumption is destructive and cannot replay stale events.
    EncounterController eventQueue;
    eventQueue.start(1u);
    for (int i = 0; i < 100; ++i) eventQueue.update(0.1f);
    const auto drainedEvents = eventQueue.consumeEvents();
    assert(!drainedEvents.empty());
    assert(eventQueue.consumeEvents().empty());

    // Reset works from every reachable stage, not just the opening state.
    const EncounterStage stages[] = {
        EncounterStage::Signal,
        EncounterStage::FirstContact,
        EncounterStage::Collapse,
        EncounterStage::Corruption,
        EncounterStage::Hunt,
        EncounterStage::Afterimage,
        EncounterStage::Finished
    };
    for (const auto target : stages) {
        EncounterController controller;
        controller.start(77u);
        for (int i = 0; i < 6000 && controller.snapshot().stage != target; ++i) {
            controller.update(0.1f);
        }
        assert(controller.snapshot().stage == target);
        controller.reset();
        assert(controller.snapshot().stage == EncounterStage::Signal);
        assert(controller.snapshot().elapsedSeconds == 0.0f);
        assert(controller.snapshot().attackIndex == 0);
        assert(!controller.snapshot().finished);
        assert(controller.consumeEvents().empty());
    }

    // Full run: stages finish in order and every attack has a warning first.
    EncounterController fullRun;
    fullRun.start(0xC0FFEEu);
    std::vector<EncounterEvent> events;
    for (int i = 0; i < 5000 && !fullRun.snapshot().finished; ++i) {
        fullRun.update(0.05f);
        auto next = fullRun.consumeEvents();
        events.insert(events.end(), next.begin(), next.end());
    }
    assert(fullRun.snapshot().stage == EncounterStage::Finished);
    assert(fullRun.snapshot().finished);
    assert(fullRun.snapshot().attackIndex > 0);

    bool sawWarning = false;
    bool sawAttack = false;
    bool sawRecovery = false;
    for (const auto event : events) {
        if (event == EncounterEvent::ShowTelegraph) {
            sawWarning = true;
            sawAttack = false;
            sawRecovery = false;
        } else if (event == EncounterEvent::BeginAttack) {
            assert(sawWarning);
            sawAttack = true;
        } else if (event == EncounterEvent::EndAttack) {
            assert(sawAttack);
            sawRecovery = true;
        }
    }
    assert(sawWarning && sawAttack && sawRecovery);

    // Mystery notebook: clues are unique, deductions require comparison,
    // and reset discards all chapter evidence (no save-file persistence).
    nightmare::MysteryNotebook notebook;
    using nightmare::Clue;
    using nightmare::Deduction;
    assert(notebook.discoveredCount() == 0);
    assert(!notebook.formDeduction(Deduction::RouteMismatch));
    assert(notebook.inspect(Clue::DisturbedCompass));
    assert(!notebook.inspect(Clue::DisturbedCompass));
    assert(notebook.discoveredCount() == 1);
    assert(!notebook.formDeduction(Deduction::RouteMismatch));
    assert(notebook.inspect(Clue::ImpossibleFootprints));
    assert(notebook.discoveredCount() == 2);
    assert(notebook.formDeduction(Deduction::RouteMismatch));
    assert(notebook.hasDeduction(Deduction::RouteMismatch));
    assert(!notebook.formDeduction(Deduction::RouteMismatch));
    assert(!notebook.hasDeduction(Deduction::MissingInterval));
    assert(notebook.inspect(Clue::TornLogPage));
    assert(notebook.formDeduction(Deduction::MissingInterval));
    assert(notebook.hasDeduction(Deduction::MissingInterval));
    assert(!notebook.inspect(static_cast<Clue>(255)));
    notebook.reset();
    assert(notebook.discoveredCount() == 0);
    assert(!notebook.hasClue(Clue::DisturbedCompass));
    assert(!notebook.hasDeduction(Deduction::RouteMismatch));
    assert(!notebook.hasDeduction(Deduction::MissingInterval));

    std::cout << "EncounterController tests passed\n";
    return 0;
}

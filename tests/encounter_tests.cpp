#include "encounter/EncounterController.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>

using nightmare::EncounterController;
using nightmare::EncounterEvent;
using nightmare::EncounterStage;

int main() {
    EncounterController first;
    EncounterController second;

    first.start(12345u);
    second.start(12345u);

    assert(first.snapshot().stage == EncounterStage::Signal);
    assert(!first.snapshot().finished);

    // Identical seeds and time steps must produce identical snapshots/events.
    for (int i = 0; i < 600; ++i) {
        first.update(1.0f / 60.0f);
        second.update(1.0f / 60.0f);
        assert(first.snapshot().stage == second.snapshot().stage);
        assert(first.snapshot().attackIndex == second.snapshot().attackIndex);
        assert(first.snapshot().telegraphActive == second.snapshot().telegraphActive);
        assert(first.snapshot().attackActive == second.snapshot().attackActive);
        assert(first.consumeEvents() == second.consumeEvents());
    }

    // A huge frame delta must be clamped, not skip the warning window.
    EncounterController clamped;
    clamped.start(1u);
    clamped.update(1000.0f);
    assert(clamped.snapshot().elapsedSeconds <= 0.1001f);

    // Reset must return every observable field to its initial state.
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

    // Progress far enough to leave the opening stage, then verify restart.
    for (int i = 0; i < 600; ++i) clamped.update(1.0f / 60.0f);
    assert(clamped.snapshot().stage != EncounterStage::Signal);
    clamped.reset();
    assert(clamped.snapshot().stage == EncounterStage::Signal);

    std::cout << "EncounterController tests passed\n";
    return 0;
}

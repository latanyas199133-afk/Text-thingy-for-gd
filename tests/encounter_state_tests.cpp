#include "../src/EncounterState.hpp"
#include <cassert>
#include <cmath>

int main() {
    Nightmare::EncounterState state;
    assert(state.phase() == Nightmare::EncounterPhase::Dormant);
    assert(state.cycleCount() == 0);

    state.begin();
    assert(state.phase() == Nightmare::EncounterPhase::Arrival);
    state.update(2.99f);
    assert(state.phase() == Nightmare::EncounterPhase::Arrival);
    state.update(0.01f);
    assert(state.phase() == Nightmare::EncounterPhase::Stalking);

    state.update(4.0f);
    assert(state.phase() == Nightmare::EncounterPhase::AttackWarning);
    state.update(1.2f);
    assert(state.phase() == Nightmare::EncounterPhase::AttackActive);
    state.update(2.0f);
    assert(state.phase() == Nightmare::EncounterPhase::Corruption);
    state.update(3.0f);
    assert(state.phase() == Nightmare::EncounterPhase::Retreat);
    state.update(2.5f);
    assert(state.phase() == Nightmare::EncounterPhase::Stalking);
    assert(state.cycleCount() == 1);

    state.update(100.0f);
    assert(state.phase() == Nightmare::EncounterPhase::Stalking);
    assert(state.cycleCount() > 1);

    state.end();
    assert(state.phase() == Nightmare::EncounterPhase::Ended);
    state.update(100.0f);
    assert(state.phase() == Nightmare::EncounterPhase::Ended);

    state.reset();
    assert(state.phase() == Nightmare::EncounterPhase::Dormant);
    assert(state.cycleCount() == 0);
    state.update(-1.0f);
    assert(state.phase() == Nightmare::EncounterPhase::Dormant);
}
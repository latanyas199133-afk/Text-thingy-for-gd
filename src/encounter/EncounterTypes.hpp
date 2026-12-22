#pragma once

#include <cstdint>

namespace nightmare {

enum class EncounterStage : std::uint8_t {
    Signal,
    FirstContact,
    Collapse,
    Corruption,
    Hunt,
    Afterimage,
    Finished
};

enum class EncounterEvent : std::uint8_t {
    None,
    ShowTelegraph,
    BeginAttack,
    EndAttack,
    StageChanged,
    EncounterFinished
};

struct EncounterSnapshot {
    EncounterStage stage = EncounterStage::Signal;
    float elapsedSeconds = 0.0f;
    float stageElapsedSeconds = 0.0f;
    std::uint32_t attackIndex = 0;
    bool telegraphActive = false;
    bool attackActive = false;
    bool finished = false;
};

} // namespace nightmare

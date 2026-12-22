#pragma once

#include "EncounterTypes.hpp"

#include <cstdint>
#include <vector>

namespace nightmare {

class EncounterController {
public:
    void start(std::uint32_t seed);
    void update(float deltaSeconds);
    void reset();

    [[nodiscard]] EncounterSnapshot snapshot() const;
    [[nodiscard]] std::vector<EncounterEvent> consumeEvents();

private:
    void advance(float deltaSeconds);
    void enterStage(EncounterStage stage);
    void scheduleNextAttack();

    EncounterSnapshot m_state{};
    std::vector<EncounterEvent> m_events;
    std::uint32_t m_seed = 1;
    float m_nextAttackAt = 0.0f;
    float m_telegraphRemaining = 0.0f;
    float m_attackRemaining = 0.0f;
    float m_recoveryRemaining = 0.0f;
};

} // namespace nightmare

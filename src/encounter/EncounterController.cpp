#include "EncounterController.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace nightmare {
namespace {
constexpr float kMaxDelta = 0.1f;
constexpr float kTelegraphDuration = 1.2f;
constexpr float kAttackDuration = 0.65f;
constexpr float kRecoveryDuration = 1.8f;

float stageDuration(EncounterStage stage) {
    switch (stage) {
        case EncounterStage::Signal: return 5.0f;
        case EncounterStage::FirstContact: return 8.0f;
        case EncounterStage::Collapse: return 8.0f;
        case EncounterStage::Corruption: return 8.0f;
        case EncounterStage::Hunt: return 8.0f;
        case EncounterStage::Afterimage: return 5.0f;
        case EncounterStage::Finished: return 0.0f;
    }
    return 0.0f;
}

EncounterStage nextStage(EncounterStage stage) {
    switch (stage) {
        case EncounterStage::Signal: return EncounterStage::FirstContact;
        case EncounterStage::FirstContact: return EncounterStage::Collapse;
        case EncounterStage::Collapse: return EncounterStage::Corruption;
        case EncounterStage::Corruption: return EncounterStage::Hunt;
        case EncounterStage::Hunt: return EncounterStage::Afterimage;
        case EncounterStage::Afterimage:
        case EncounterStage::Finished: return EncounterStage::Finished;
    }
    return EncounterStage::Finished;
}
} // namespace

void EncounterController::start(std::uint32_t seed) {
    reset();
    m_seed = seed == 0 ? 1 : seed;
    m_state.stage = EncounterStage::Signal;
    m_nextAttackAt = 0.0f;
}

void EncounterController::reset() {
    m_state = {};
    m_events.clear();
    m_seed = 1;
    m_nextAttackAt = 0.0f;
    m_telegraphRemaining = 0.0f;
    m_attackRemaining = 0.0f;
    m_recoveryRemaining = 0.0f;
}

EncounterSnapshot EncounterController::snapshot() const {
    return m_state;
}

std::vector<EncounterEvent> EncounterController::consumeEvents() {
    auto events = std::move(m_events);
    m_events.clear();
    return events;
}

void EncounterController::scheduleNextAttack() {
    // Seeded, bounded variation keeps runs reproducible without making attacks unfair.
    m_seed = m_seed * 1664525u + 1013904223u;
    const float variation = static_cast<float>((m_seed >> 16) % 61u) / 100.0f;
    m_nextAttackAt = m_state.stageElapsedSeconds + 2.0f + variation;
}

void EncounterController::enterStage(EncounterStage stage) {
    m_state.stage = stage;
    m_state.stageElapsedSeconds = 0.0f;
    m_state.telegraphActive = false;
    m_state.attackActive = false;
    m_telegraphRemaining = 0.0f;
    m_attackRemaining = 0.0f;
    m_recoveryRemaining = 0.0f;
    m_events.push_back(EncounterEvent::StageChanged);

    if (stage == EncounterStage::Finished) {
        m_state.finished = true;
        m_events.push_back(EncounterEvent::EncounterFinished);
    } else if (stage == EncounterStage::FirstContact) {
        scheduleNextAttack();
    }
}

void EncounterController::advance(float deltaSeconds) {
    if (m_state.finished || deltaSeconds <= 0.0f) return;

    m_state.elapsedSeconds += deltaSeconds;
    m_state.stageElapsedSeconds += deltaSeconds;

    const float duration = stageDuration(m_state.stage);
    if (duration > 0.0f && m_state.stageElapsedSeconds >= duration) {
        enterStage(nextStage(m_state.stage));
        return;
    }

    if (m_state.stage < EncounterStage::FirstContact ||
        m_state.stage > EncounterStage::Hunt) {
        return;
    }

    if (m_state.telegraphActive) {
        m_telegraphRemaining -= deltaSeconds;
        if (m_telegraphRemaining <= 0.0f) {
            m_state.telegraphActive = false;
            m_state.attackActive = true;
            m_attackRemaining = kAttackDuration;
            ++m_state.attackIndex;
            m_events.push_back(EncounterEvent::BeginAttack);
        }
    } else if (m_state.attackActive) {
        m_attackRemaining -= deltaSeconds;
        if (m_attackRemaining <= 0.0f) {
            m_state.attackActive = false;
            m_recoveryRemaining = kRecoveryDuration;
            m_events.push_back(EncounterEvent::EndAttack);
        }
    } else if (m_recoveryRemaining > 0.0f) {
        m_recoveryRemaining -= deltaSeconds;
        if (m_recoveryRemaining <= 0.0f) {
            scheduleNextAttack();
        }
    } else if (m_state.stageElapsedSeconds >= m_nextAttackAt) {
        m_state.telegraphActive = true;
        m_telegraphRemaining = kTelegraphDuration;
        m_events.push_back(EncounterEvent::ShowTelegraph);
    }
}

void EncounterController::update(float deltaSeconds) {
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f || m_state.finished) {
        return;
    }

    // Large frame stalls are deliberately clamped so a warning cannot be skipped.
    advance(std::min(deltaSeconds, kMaxDelta));
}

} // namespace nightmare

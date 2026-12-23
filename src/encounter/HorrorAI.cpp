#include "HorrorAI.hpp"

#include <algorithm>
#include <cmath>

namespace nightmare {
namespace {
constexpr float kPi = 3.14159265358979323846f;

float length(HorrorPoint point) {
    return std::sqrt(point.x * point.x + point.y * point.y);
}

HorrorPoint normalized(HorrorPoint point, HorrorPoint fallback = {0.0f, -1.0f}) {
    const float magnitude = length(point);
    if (magnitude < 0.001f) return fallback;
    return {point.x / magnitude, point.y / magnitude};
}

HorrorPoint clampToWorld(HorrorPoint point, HorrorPoint minimum, HorrorPoint maximum) {
    return {
        std::max(minimum.x, std::min(maximum.x, point.x)),
        std::max(minimum.y, std::min(maximum.y, point.y))
    };
}

void moveTowards(HorrorPoint& current, HorrorPoint target, float speed, float deltaSeconds) {
    const HorrorPoint difference{target.x - current.x, target.y - current.y};
    const float distance = length(difference);
    if (distance < 0.001f) return;
    const float step = std::min(distance, speed * deltaSeconds);
    current.x += difference.x / distance * step;
    current.y += difference.y / distance * step;
}
} // namespace

void HorrorAI::reset(std::uint32_t seed, HorrorPoint initialPosition) {
    m_randomState = seed == 0u ? 1u : seed;
    m_state = {};
    m_state.position = initialPosition;
    m_state.behavior = HorrorBehavior::Dormant;
    m_stalkingTarget = initialPosition;
    m_behaviorTimer = 0.0f;
    m_opacityTarget = 0.0f;
}

float HorrorAI::randomUnit() {
    m_randomState = m_randomState * 1664525u + 1013904223u;
    return static_cast<float>((m_randomState >> 8) & 0x00FFFFFFu) / 16777215.0f;
}

void HorrorAI::chooseStalkingOffset(HorrorPoint playerPosition, HorrorPoint playerFacing) {
    const HorrorPoint facing = normalized(playerFacing);
    const float side = randomUnit() > 0.5f ? 1.0f : -1.0f;
    const float behindDistance = 300.0f + randomUnit() * 150.0f;
    const float sideDistance = 180.0f + randomUnit() * 120.0f;
    m_stalkingTarget = {
        playerPosition.x - facing.x * behindDistance - facing.y * sideDistance * side,
        playerPosition.y - facing.y * behindDistance + facing.x * sideDistance * side
    };
}

void HorrorAI::beginVanish() {
    m_state.behavior = HorrorBehavior::Vanishing;
    m_behaviorTimer = 0.25f;
    m_opacityTarget = 0.0f;
}

HorrorAISnapshot HorrorAI::update(float deltaSeconds, HorrorPoint playerPosition,
                                  HorrorPoint playerVelocity, HorrorPoint playerFacing,
                                  bool encounterActive, bool playerHasLineOfSight, HorrorPoint worldMinimum,
                                  HorrorPoint worldMaximum) {
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) return m_state;
    const float dt = std::min(deltaSeconds, 0.05f);

    if (!encounterActive) {
        m_state.opacity = std::max(0.0f, m_state.opacity - dt * 3.0f);
        if (m_state.opacity <= 0.001f) m_state.behavior = HorrorBehavior::Dormant;
        return m_state;
    }

    const HorrorPoint facing = normalized(playerFacing);
    const float playerSpeed = length(playerVelocity);
    HorrorPoint toHorror{
        m_state.position.x - playerPosition.x,
        m_state.position.y - playerPosition.y
    };
    float distance = length(toHorror);
    const HorrorPoint towardHorror = normalized(toHorror, facing);
    const float playerLookingAtHorror =
        facing.x * towardHorror.x + facing.y * towardHorror.y;

    if (m_state.behavior == HorrorBehavior::Dormant) {
        m_state.behavior = HorrorBehavior::Watching;
        m_behaviorTimer = 0.9f + randomUnit() * 0.8f;
        chooseStalkingOffset(playerPosition, facing);
        m_state.opacity = 0.04f;
    }

    m_behaviorTimer -= dt;
    switch (m_state.behavior) {
        case HorrorBehavior::Dormant:
            break;

        case HorrorBehavior::Watching:
            m_state.opacity = std::min(0.48f, m_state.opacity + dt * 0.22f);
            // It waits for movement, or changes position after a short observation.
            if (playerSpeed > 32.0f || m_behaviorTimer <= 0.0f) {
                chooseStalkingOffset(playerPosition, facing);
                m_state.behavior = HorrorBehavior::Stalking;
                m_behaviorTimer = 0.9f + randomUnit() * 0.7f;
            }
            break;

        case HorrorBehavior::Stalking:
            m_state.opacity = std::min(0.82f, m_state.opacity + dt * 0.55f);
            if (m_behaviorTimer <= 0.0f) {
                chooseStalkingOffset(playerPosition, facing);
                m_behaviorTimer = 0.8f + randomUnit() * 0.8f;
            }
            moveTowards(m_state.position, m_stalkingTarget, 82.0f, dt);
            toHorror = {m_state.position.x - playerPosition.x,
                        m_state.position.y - playerPosition.y};
            distance = length(toHorror);
            if (playerHasLineOfSight &&
                (distance < 390.0f ||
                 (distance < 650.0f && playerLookingAtHorror > 0.78f))) {
                m_state.behavior = HorrorBehavior::Feinting;
                m_behaviorTimer = 0.38f + randomUnit() * 0.24f;
            }
            break;

        case HorrorBehavior::Feinting:
            m_state.opacity = std::min(1.0f, m_state.opacity + dt * 1.8f);
            moveTowards(m_state.position, playerPosition, 138.0f, dt);
            if (m_behaviorTimer <= 0.0f ||
                (playerHasLineOfSight && playerLookingAtHorror > 0.88f)) {
                beginVanish();
            }
            break;

        case HorrorBehavior::Vanishing:
            m_state.opacity = std::max(0.0f, m_state.opacity - dt * 3.6f);
            if (m_state.opacity <= 0.001f) {
                const float angle = randomUnit() * 2.0f * kPi;
                const float radius = 470.0f + randomUnit() * 270.0f;
                m_state.position = {
                    playerPosition.x + std::cos(angle) * radius,
                    playerPosition.y + std::sin(angle) * radius
                };
                m_state.position = clampToWorld(m_state.position, worldMinimum, worldMaximum);
                chooseStalkingOffset(playerPosition, facing);
                m_state.behavior = HorrorBehavior::Watching;
                m_behaviorTimer = 1.0f + randomUnit() * 1.6f;
                m_state.opacity = 0.025f;
            }
            break;
    }

    m_state.position = clampToWorld(m_state.position, worldMinimum, worldMaximum);
    return m_state;
}

HorrorAISnapshot HorrorAI::snapshot() const {
    return m_state;
}

} // namespace nightmare

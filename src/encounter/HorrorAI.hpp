#pragma once

#include <cstdint>

namespace nightmare {

struct HorrorPoint {
    float x = 0.0f;
    float y = 0.0f;
};

enum class HorrorBehavior : std::uint8_t {
    Dormant,
    Watching,
    Stalking,
    Feinting,
    Vanishing
};

struct HorrorAISnapshot {
    HorrorPoint position{};
    HorrorBehavior behavior = HorrorBehavior::Dormant;
    float opacity = 0.0f;
};

class HorrorAI {
public:
    void reset(std::uint32_t seed, HorrorPoint initialPosition);
    HorrorAISnapshot update(float deltaSeconds, HorrorPoint playerPosition,
                            HorrorPoint playerVelocity, HorrorPoint playerFacing,
                            bool encounterActive, bool playerHasLineOfSight = true,
                            HorrorPoint worldMinimum = {90.0f, 90.0f},
                            HorrorPoint worldMaximum = {2110.0f, 1410.0f});
    [[nodiscard]] HorrorAISnapshot snapshot() const;

private:
    float randomUnit();
    void chooseStalkingOffset(HorrorPoint playerPosition, HorrorPoint playerFacing);
    void beginVanish();

    HorrorAISnapshot m_state{};
    HorrorPoint m_stalkingTarget{};
    std::uint32_t m_randomState = 0x91E10DA5u;
    float m_behaviorTimer = 0.0f;
    float m_opacityTarget = 0.0f;
};

} // namespace nightmare

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nightmare {

// The complete mystery is told through exactly 63 individually discoverable
// ancient writings. The first three are exposed by the current prototype.
enum class AncientWriting : std::uint8_t {
    FirstAccount = 0,
    SecondFragment = 1,
    ThirdFragment = 2,
    Writing04 = 3,
    Writing05 = 4,
    Writing06 = 5,
    Writing07 = 6,
    Writing08 = 7,
    Writing09 = 8,
    Writing10 = 9,
    Writing11 = 10,
    Writing12 = 11,
    Writing13 = 12,
    Writing14 = 13,
    Writing15 = 14,
    Writing16 = 15,
    Writing17 = 16,
    Writing18 = 17,
    Writing19 = 18,
    Writing20 = 19,
    Writing21 = 20,
    Writing22 = 21,
    Writing23 = 22,
    Writing24 = 23,
    Writing25 = 24,
    Writing26 = 25,
    Writing27 = 26,
    Writing28 = 27,
    Writing29 = 28,
    Writing30 = 29,
    Writing31 = 30,
    Writing32 = 31,
    Writing33 = 32,
    Writing34 = 33,
    Writing35 = 34,
    Writing36 = 35,
    Writing37 = 36,
    Writing38 = 37,
    Writing39 = 38,
    Writing40 = 39,
    Writing41 = 40,
    Writing42 = 41,
    Writing43 = 42,
    Writing44 = 43,
    Writing45 = 44,
    Writing46 = 45,
    Writing47 = 46,
    Writing48 = 47,
    Writing49 = 48,
    Writing50 = 49,
    Writing51 = 50,
    Writing52 = 51,
    Writing53 = 52,
    Writing54 = 53,
    Writing55 = 54,
    Writing56 = 55,
    Writing57 = 56,
    Writing58 = 57,
    Writing59 = 58,
    Writing60 = 59,
    Writing61 = 60,
    Writing62 = 61,
    Writing63 = 62
};

enum class Deduction : std::uint8_t {
    None = 0,
    ReconstructedAccount = 1
};

class MysteryNotebook {
public:
    static constexpr std::size_t writingCount = 63;

    bool read(AncientWriting writing) {
        const auto index = static_cast<std::size_t>(writing);
        if (index >= writingCount || m_readings[index]) return false;
        m_readings[index] = true;
        ++m_readCount;
        return true;
    }

    [[nodiscard]] bool hasRead(AncientWriting writing) const {
        const auto index = static_cast<std::size_t>(writing);
        return index < writingCount && m_readings[index];
    }

    [[nodiscard]] std::size_t readCount() const {
        return m_readCount;
    }

    // The larger account can only be reconstructed after all 63 writings
    // have been found. Discovery state remains transient for this prototype.
    bool connectStory() {
        if (m_readCount != writingCount || m_storyConnected) return false;
        m_storyConnected = true;
        return true;
    }

    [[nodiscard]] bool hasDeduction(Deduction deduction) const {
        return deduction == Deduction::ReconstructedAccount && m_storyConnected;
    }

    [[nodiscard]] bool storyConnected() const {
        return m_storyConnected;
    }

    void reset() {
        m_readings.fill(false);
        m_readCount = 0;
        m_storyConnected = false;
    }

private:
    std::array<bool, writingCount> m_readings{};
    std::size_t m_readCount = 0;
    bool m_storyConnected = false;
};

} // namespace nightmare

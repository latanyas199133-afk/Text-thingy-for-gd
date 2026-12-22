#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nightmare {

// Each ancient writing is one incomplete part of a larger account.
enum class AncientWriting : std::uint8_t {
    FirstAccount = 0,
    SecondFragment = 1,
    ThirdFragment = 2
};

enum class Deduction : std::uint8_t {
    None = 0,
    ReconstructedAccount = 1
};

class MysteryNotebook {
public:
    static constexpr std::size_t writingCount = 3;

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

    // The complete account cannot be reconstructed from the opening alone.
    // Every fragment is required; the order is fixed by the ancient text.
    bool connectStory() {
        if (m_readCount != writingCount ||
            !hasRead(AncientWriting::FirstAccount) ||
            !hasRead(AncientWriting::SecondFragment) ||
            !hasRead(AncientWriting::ThirdFragment) ||
            m_storyConnected) {
            return false;
        }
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

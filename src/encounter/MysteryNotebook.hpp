#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nightmare {

// Every discoverable clue is an ancient written fragment.
enum class AncientWriting : std::uint8_t {
    FirstAccount = 0,
    SecondFragment = 1,
    ThirdFragment = 2
};

enum class Deduction : std::uint8_t {
    None = 0,
    SharedWitness = 1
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

    // A tentative connection is possible only after reading both accounts.
    bool formDeduction(Deduction deduction) {
        if (deduction != Deduction::SharedWitness ||
            !hasRead(AncientWriting::FirstAccount) ||
            !hasRead(AncientWriting::SecondFragment) || m_sharedWitness) {
            return false;
        }
        m_sharedWitness = true;
        return true;
    }

    [[nodiscard]] bool hasDeduction(Deduction deduction) const {
        return deduction == Deduction::SharedWitness && m_sharedWitness;
    }

    void reset() {
        m_readings.fill(false);
        m_readCount = 0;
        m_sharedWitness = false;
    }

private:
    std::array<bool, writingCount> m_readings{};
    std::size_t m_readCount = 0;
    bool m_sharedWitness = false;
};

} // namespace nightmare

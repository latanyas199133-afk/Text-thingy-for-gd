#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nightmare {

// Chapter-one evidence is deliberately observational. These clues do not
// identify a Horror or explain why the crew is being pursued.
enum class Clue : std::uint8_t {
    DisturbedCompass = 0,
    ImpossibleFootprints = 1,
    TornLogPage = 2
};

enum class Deduction : std::uint8_t {
    None = 0,
    RouteMismatch = 1,
    MissingInterval = 2
};

class MysteryNotebook {
public:
    static constexpr std::size_t clueCount = 3;

    // Returns true only the first time a clue is inspected.
    bool inspect(Clue clue) {
        const auto index = static_cast<std::size_t>(clue);
        if (index >= clueCount || m_clues[index]) return false;
        m_clues[index] = true;
        ++m_clueCount;
        return true;
    }

    [[nodiscard]] bool hasClue(Clue clue) const {
        const auto index = static_cast<std::size_t>(clue);
        return index < clueCount && m_clues[index];
    }

    [[nodiscard]] std::size_t discoveredCount() const {
        return m_clueCount;
    }

    // Deductions are explicitly tentative and require evidence comparison.
    bool formDeduction(Deduction deduction) {
        switch (deduction) {
            case Deduction::RouteMismatch:
                if (!hasClue(Clue::DisturbedCompass) ||
                    !hasClue(Clue::ImpossibleFootprints) || m_routeMismatch) {
                    return false;
                }
                m_routeMismatch = true;
                return true;
            case Deduction::MissingInterval:
                if (!hasClue(Clue::DisturbedCompass) ||
                    !hasClue(Clue::TornLogPage) || m_missingInterval) {
                    return false;
                }
                m_missingInterval = true;
                return true;
            case Deduction::None:
                return false;
        }
        return false;
    }

    [[nodiscard]] bool hasDeduction(Deduction deduction) const {
        switch (deduction) {
            case Deduction::RouteMismatch: return m_routeMismatch;
            case Deduction::MissingInterval: return m_missingInterval;
            case Deduction::None: return false;
        }
        return false;
    }

    void reset() {
        m_clues.fill(false);
        m_clueCount = 0;
        m_routeMismatch = false;
        m_missingInterval = false;
    }

private:
    std::array<bool, clueCount> m_clues{};
    std::size_t m_clueCount = 0;
    bool m_routeMismatch = false;
    bool m_missingInterval = false;
};

} // namespace nightmare

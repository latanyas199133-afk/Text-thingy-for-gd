#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>

using namespace geode::prelude;

namespace {
    bool hasWhitespace(const std::string& text) {
        return text.find_first_of(" \\t\\n") != std::string::npos;
    }

    bool looksLikeDestructiveCollapse(
        const std::string& previous,
        const std::string& current
    ) {
        // Only recover when a multi-word message collapses to a tiny value.
        if (previous.size() < 6 || current.empty() || !hasWhitespace(previous)) {
            return false;
        }

        // Android keyboards can turn a double-space into a period. If that
        // operation replaces the entire field, restore the message.
        if (current == "." || current == ".." || current == "...") {
            return true;
        }

        // Also catch the original failure: a long message becoming one word.
        if (hasWhitespace(current) || previous.size() < 10) {
            return false;
        }

        return current.size() + 4 < previous.size();
    }
}

class $modify(TextProtectorInput, CCTextInputNode) {
    struct Fields {
        std::string lastGoodText;
        bool restoring = false;
    };

    void textChanged() {
        CCTextInputNode::textChanged();

        if (m_fields->restoring) {
            return;
        }

        const std::string current = this->getString();

        if (looksLikeDestructiveCollapse(m_fields->lastGoodText, current)) {
            log::warn(
                "GD Text Protector: recovered text after a destructive replacement"
            );

            m_fields->restoring = true;
            this->setString(m_fields->lastGoodText);
            m_fields->restoring = false;
            return;
        }

        // Keep the latest non-empty text as a recovery point. An empty
        // intermediate state can occur during keyboard replacement.
        if (!current.empty()) {
            m_fields->lastGoodText = current;
        }
    }
};

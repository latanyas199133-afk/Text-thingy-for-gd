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
        // This deliberately targets the reported failure: a multi-word
        // message suddenly becoming one short autocorrected word.
        if (previous.size() < 10 || current.empty()) {
            return false;
        }

        if (!hasWhitespace(previous) || hasWhitespace(current)) {
            return false;
        }

        // Avoid restoring for small edits or ordinary word corrections.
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

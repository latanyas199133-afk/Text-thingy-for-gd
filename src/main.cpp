#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>

using namespace geode::prelude;

namespace {
    bool hasWhitespace(const std::string& text) {
        return text.find_first_of(" \t\n") != std::string::npos;
    }

    bool looksLikeDestructiveCollapse(
        const std::string& previous,
        const std::string& incoming
    ) {
        if (previous.size() < 5 || incoming.empty() || !hasWhitespace(previous)) {
            return false;
        }

        // Android's double-space shortcut can replace the whole field with
        // punctuation. Intercept it before CCTextInputNode updates its label.
        if (incoming == "." || incoming == ".." || incoming == "...") {
            return true;
        }

        // Android autocorrect has also been observed replacing a whole
        // multi-word message with just the corrected word.
        if (hasWhitespace(incoming)) {
            return false;
        }

        // Reject only a dramatic collapse, not ordinary edits.
        return incoming.size() <= 24 && incoming.size() * 2 < previous.size();
    }
}

class $modify(TextProtectorInput, CCTextInputNode) {
    struct Fields {
        std::string lastGoodText;
        bool restoring = false;
    };

    void setString(std::string incoming) {
        if (!m_fields->restoring &&
            looksLikeDestructiveCollapse(m_fields->lastGoodText, incoming)) {
            log::warn(
                "GD Text Protector: blocked destructive Android keyboard replacement"
            );

            auto recovery = m_fields->lastGoodText;
            m_fields->restoring = true;
            CCTextInputNode::setString(recovery);
            m_fields->restoring = false;
            return;
        }

        CCTextInputNode::setString(incoming);

        if (!m_fields->restoring && !incoming.empty()) {
            m_fields->lastGoodText = incoming;
        }
    }

    void textChanged() {
        CCTextInputNode::textChanged();

        if (m_fields->restoring) {
            return;
        }

        const std::string current = this->getString();
        if (!current.empty() &&
            !looksLikeDestructiveCollapse(m_fields->lastGoodText, current)) {
            m_fields->lastGoodText = current;
        }
    }
};

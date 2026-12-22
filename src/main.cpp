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

        // Some Android keyboards turn a double-space into a period and, in
        // the affected GD field, the resulting value can become punctuation.
        if (incoming == "." || incoming == ".." || incoming == "...") {
            return true;
        }

        // Do not interfere with ordinary multi-word edits.
        if (hasWhitespace(incoming)) {
            return false;
        }

        // Catch a full-message autocorrect collapse to one short word.
        return incoming.size() <= 24 && incoming.size() * 2 < previous.size();
    }
}

class $modify(TextProtectorInput, CCTextInputNode) {
    struct Fields {
        std::string lastGoodText;
        bool restoring = false;
    };

    void restoreLastGoodText() {
        if (m_fields->restoring || m_fields->lastGoodText.empty()) {
            return;
        }

        auto recovery = m_fields->lastGoodText;
        m_fields->restoring = true;
        CCTextInputNode::setString(recovery);
        m_fields->restoring = false;
    }

    void setString(std::string incoming) {
        if (!m_fields->restoring &&
            looksLikeDestructiveCollapse(m_fields->lastGoodText, incoming)) {
            log::warn("GD Text Protector: blocked destructive replacement in setString");
            restoreLastGoodText();
            return;
        }

        CCTextInputNode::setString(incoming);

        if (!m_fields->restoring && !incoming.empty()) {
            m_fields->lastGoodText = incoming;
        }
    }

    void textChanged() {
        // Android's native IME path can update CCTextFieldTTF directly,
        // bypassing CCTextInputNode::setString. Therefore the recovery check
        // must also run here, after the field has actually changed.
        CCTextInputNode::textChanged();

        if (m_fields->restoring) {
            return;
        }

        const std::string current = this->getString();
        if (looksLikeDestructiveCollapse(m_fields->lastGoodText, current)) {
            log::warn("GD Text Protector: recovered destructive Android IME text change");
            restoreLastGoodText();
            return;
        }

        // Keep the most recent valid non-empty content. Empty intermediate
        // IME states are ignored so a delete/insert replacement cannot erase
        // the recovery point between callbacks.
        if (!current.empty()) {
            m_fields->lastGoodText = current;
        }
    }
};

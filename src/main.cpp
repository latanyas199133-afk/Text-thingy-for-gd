#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>

using namespace geode::prelude;

namespace {
    bool hasWhitespace(const std::string& text) {
        return text.find_first_of(" \\t\\n") != std::string::npos;
    }

    bool endsWithSpace(const std::string& text) {
        return !text.empty() && (text.back() == ' ' || text.back() == '\\t');
    }

    bool looksLikeDestructiveCollapse(
        const std::string& previous,
        const std::string& incoming
    ) {
        if (previous.size() < 5 || incoming.empty() || !hasWhitespace(previous)) {
            return false;
        }

        if (incoming == "." || incoming == ".." || incoming == "...") {
            return true;
        }

        if (hasWhitespace(incoming)) {
            return false;
        }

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

    // Catch the Android keyboard's double-space substitution before the
    // native text field inserts the period. Returning true consumes the
    // insertion, preventing the period from reaching the field.
    bool onTextFieldInsertText(
        cocos2d::CCTextFieldTTF* sender,
        char const* text,
        int length,
        cocos2d::enumKeyCodes keyCodes
    ) {
        if (!m_fields->restoring && text && length > 0) {
            const std::string inserted(text, static_cast<size_t>(length));
            const std::string current = this->getString();

            const bool periodInsertion = inserted == "." || inserted == ". ";
            const bool followsSpace =
                endsWithSpace(current) || endsWithSpace(m_fields->lastGoodText);

            if (periodInsertion && followsSpace) {
                const std::string& preserved =
                    endsWithSpace(current) ? current : m_fields->lastGoodText;

                if (!preserved.empty()) {
                    log::info("GD Text Protector: intercepted Android double-space period");
                    m_fields->restoring = true;
                    CCTextInputNode::setString(preserved);
                    m_fields->restoring = false;
                }
                return true;
            }
        }

        return CCTextInputNode::onTextFieldInsertText(sender, text, length, keyCodes);
    }

    void textChanged() {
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

        if (!current.empty()) {
            m_fields->lastGoodText = current;
        }
    }
};

#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <chrono>

using namespace geode::prelude;

namespace {
    using Clock = std::chrono::steady_clock;

    bool hasWhitespace(const std::string& text) {
        return text.find_first_of(" \t\n") != std::string::npos;
    }

    bool endsWithSpace(const std::string& text) {
        return !text.empty() && (text.back() == ' ' || text.back() == '\t');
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
        std::string textBeforeDeleteBurst;
        std::string textBeforeSpaceDelete;
        Clock::time_point lastDeleteAt{};
        Clock::time_point spaceDeleteAt{};
        bool hasDeleteBurst = false;
        bool hasDeletedTrailingSpace = false;
        bool restoring = false;
    };

    void restoreText(const std::string& text) {
        if (m_fields->restoring || text.empty()) {
            return;
        }

        m_fields->restoring = true;
        CCTextInputNode::setString(text);
        m_fields->restoring = false;
        m_fields->lastGoodText = text;
    }

    void restoreLastGoodText() {
        restoreText(m_fields->lastGoodText);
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

    // Keep the text from before Android removes the first space in its
    // double-space-to-period sequence. The keyboard can issue deletion and
    // insertion as separate callbacks.
    bool onTextFieldDeleteBackward(
        cocos2d::CCTextFieldTTF* sender,
        char const* deletedText,
        int length
    ) {
        const auto now = Clock::now();
        const std::string current = this->getString().c_str();

        if (!m_fields->hasDeleteBurst ||
            now - m_fields->lastDeleteAt > std::chrono::milliseconds(800)) {
            m_fields->textBeforeDeleteBurst =
                m_fields->lastGoodText.empty() ? std::string(current.c_str()) : m_fields->lastGoodText;
        }

        m_fields->hasDeleteBurst = true;
        m_fields->lastDeleteAt = now;

        if (deletedText && length == 1 && deletedText[0] == ' ' &&
            endsWithSpace(current)) {
            m_fields->textBeforeSpaceDelete = current;
            m_fields->spaceDeleteAt = now;
            m_fields->hasDeletedTrailingSpace = true;
        }

        return CCTextInputNode::onTextFieldDeleteBackward(
            sender, deletedText, length
        );
    }

    // CCTextFieldDelegate returns true to reject an insertion.
    bool onTextFieldInsertText(
        cocos2d::CCTextFieldTTF* sender,
        char const* text,
        int length,
        cocos2d::enumKeyCodes keyCodes
    ) {
        if (!m_fields->restoring && text && length > 0) {
            const std::string inserted(text, static_cast<size_t>(length));
            const auto now = Clock::now();

            const bool recentSpaceDelete =
                m_fields->hasDeletedTrailingSpace &&
                now - m_fields->spaceDeleteAt <= std::chrono::milliseconds(500);
            const bool periodInsertion =
                inserted == "." || inserted == ". " || inserted == " .";

            const std::string current = this->getString();
            if (periodInsertion &&
                (endsWithSpace(current) || endsWithSpace(m_fields->lastGoodText) ||
                 recentSpaceDelete)) {
                const std::string preserved = recentSpaceDelete
                    ? m_fields->textBeforeSpaceDelete
                    : (endsWithSpace(current) ? current : m_fields->lastGoodText);

                log::info("GD Text Protector: rejected Android double-space period");
                restoreText(preserved);
                m_fields->hasDeletedTrailingSpace = false;
                m_fields->hasDeleteBurst = false;
                return true;
            }

            // Any other committed character ends the immediate space-delete
            // sequence, but keep the broader replacement snapshot briefly.
            m_fields->hasDeletedTrailingSpace = false;
        }

        return CCTextInputNode::onTextFieldInsertText(sender, text, length, keyCodes);
    }

    void textChanged() {
        CCTextInputNode::textChanged();

        if (m_fields->restoring) {
            return;
        }

        const std::string current = this->getString().c_str();
        const auto now = Clock::now();

        // Android autocorrect can delete the old text and insert the corrected
        // word in separate callbacks. Compare against the text from before the
        // deletion burst, not the progressively shortened intermediate value.
        if (m_fields->hasDeleteBurst) {
            const bool snapshotStillFresh =
                now - m_fields->lastDeleteAt <= std::chrono::milliseconds(800);

            if (snapshotStillFresh &&
                looksLikeDestructiveCollapse(m_fields->textBeforeDeleteBurst, current)) {
                log::warn("GD Text Protector: recovered Android IME replacement");
                restoreText(m_fields->textBeforeDeleteBurst);
                m_fields->hasDeleteBurst = false;
                m_fields->hasDeletedTrailingSpace = false;
                return;
            }

            if (!snapshotStillFresh) {
                m_fields->hasDeleteBurst = false;
            }
        }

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

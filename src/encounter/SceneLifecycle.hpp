#pragma once

// Small, engine-independent lifecycle state used by NightmareScene.
// Keeping this logic separate makes duplicate scene transitions testable
// without constructing Cocos2d objects.
namespace nightmare {

class SceneLifecycle final {
public:
    static bool tryOpen() {
        if (s_isOpen) return false;
        s_isOpen = true;
        return true;
    }

    static void markClosed() {
        s_isOpen = false;
    }

    bool beginLeaving() {
        if (m_isLeaving) return false;
        m_isLeaving = true;
        return true;
    }

    void cancelLeaving() {
        m_isLeaving = false;
    }

    bool isLeaving() const {
        return m_isLeaving;
    }

private:
    inline static bool s_isOpen = false;
    bool m_isLeaving = false;
};

} // namespace nightmare

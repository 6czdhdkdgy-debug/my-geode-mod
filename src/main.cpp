#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
using namespace geode::prelude;

class $modify(BufferedPlayer, PlayerObject) {
    struct Fields {
        float timeLeft = 0.f;   // seconds left on the buffered click
        bool held = false;      // is the button still down?
    };

    // Cube, ball, robot, spider: a click only does something on the ground
    bool isGroundMode() {
        return !m_isShip && !m_isBird && !m_isDart && !m_isSwing;
    }

    bool touchingOrb() {
        return !m_touchedRings.empty();
    }

    bool active() {
        return Mod::get()->getSettingValue<bool>("buffer-enabled")
            && PlayLayer::get() != nullptr;
    }

    bool pushButton(PlayerButton btn) {
        if (btn == PlayerButton::Jump && active()) {
            auto mod = Mod::get();
            bool landings = mod->getSettingValue<bool>("buffer-landings");
            bool orbs = mod->getSettingValue<bool>("buffer-orbs");
            m_fields->held = true;

            // Already on an orb: the game handles this click itself
            if (!touchingOrb()) {
                bool want = false;
                if (isGroundMode()) {
                    // Ground modes: early click before landing (or before an orb)
                    want = !m_isOnGround && (landings || orbs);
                } else {
                    // Ship, UFO, wave, swing: clicks always work, so only orbs matter
                    want = orbs;
                }
                if (want) {
                    float ms = mod->getSettingValue<double>("buffer-window");
                    m_fields->timeLeft = ms / 1000.f;
                }
            }
        }
        return PlayerObject::pushButton(btn);
    }

    bool releaseButton(PlayerButton btn) {
        if (btn == PlayerButton::Jump) m_fields->held = false;
        return PlayerObject::releaseButton(btn);
    }

    void update(float dt) {
        PlayerObject::update(dt);
        if (m_fields->timeLeft <= 0.f || !active()) return;

        m_fields->timeLeft -= dt;

        auto mod = Mod::get();
        bool land = mod->getSettingValue<bool>("buffer-landings")
            && isGroundMode() && m_isOnGround;
        bool orb = mod->getSettingValue<bool>("buffer-orbs")
            && touchingOrb();

        if (land || orb) {
            m_fields->timeLeft = 0.f;
            PlayerObject::pushButton(PlayerButton::Jump);
            // Click was already released: release now too
            if (!m_fields->held) PlayerObject::releaseButton(PlayerButton::Jump);
        }
    }
};

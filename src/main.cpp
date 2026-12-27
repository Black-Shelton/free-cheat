#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike &&
            Mod::get()->getSettingValue<bool>("godmode")) return;
        PlayLayer::destroyPlayer(player, object);
    }
};

class $modify(FlyPlayer, PlayerObject) {
    struct Fields {
        bool holding = false;
    };

    bool pushButton(PlayerButton button) {
        if (button == PlayerButton::Jump) m_fields->holding = true;
        return PlayerObject::pushButton(button);
    }

    bool releaseButton(PlayerButton button) {
        if (button == PlayerButton::Jump) m_fields->holding = false;
        return PlayerObject::releaseButton(button);
    }

    void update(float dt) {
        if (PlayLayer::get() && Mod::get()->getSettingValue<bool>("fly")) {
            double speed = m_fields->holding ? 8.0 : -8.0;
            m_yVelocity = m_isUpsideDown ? -speed : speed;
        }
        PlayerObject::update(dt);
    }
};

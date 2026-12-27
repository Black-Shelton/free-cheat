#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/OverlayManager.hpp>

using namespace geode::prelude;

static bool isOn(char const* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}

static constexpr char const* KEYS[4] = {"noclip", "fly", "godmode", "unlock"};
static constexpr char const* NAMES[4] = {"NoClip", "Fly", "GodMode", "All Skins"};

class CheatOverlay : public CCLayer {
    CCDrawNode* m_button = nullptr;
    CCLayerColor* m_shade = nullptr;
    CCLayerColor* m_panel = nullptr;
    CCLayerColor* m_rows[4] = {};
    CCLabelBMFont* m_labels[4] = {};
    CCPoint m_start, m_offset;
    bool m_onButton = false;
    bool m_moved = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        this->setID("cheat-overlay"_spr);
        auto win = CCDirector::get()->getWinSize();

        m_shade = CCLayerColor::create({0, 0, 0, 150});
        this->addChild(m_shade);

        m_panel = CCLayerColor::create({0, 0, 0, 255}, 220.f, 190.f);
        m_panel->setPosition({(win.width - 220.f) / 2, (win.height - 190.f) / 2});
        this->addChild(m_panel);

        auto title = CCLabelBMFont::create("Free Cheats", "goldFont.fnt");
        title->setScale(.65f);
        title->setPosition({110.f, 170.f});
        m_panel->addChild(title);

        for (int i = 0; i < 4; i++) {
            m_rows[i] = CCLayerColor::create({60, 60, 60, 255}, 200.f, 28.f);
            m_rows[i]->setPosition({10.f, 120.f - i * 34.f});
            m_panel->addChild(m_rows[i]);

            m_labels[i] = CCLabelBMFont::create("", "bigFont.fnt");
            m_labels[i]->setPosition({100.f, 14.f});
            m_rows[i]->addChild(m_labels[i]);
            this->refresh(i);
        }

        m_button = CCDrawNode::create();
        m_button->drawDot({0.f, 0.f}, 21.f, ccc4f(1.f, 1.f, 1.f, 1.f));
        m_button->drawDot({0.f, 0.f}, 18.f, ccc4f(.45f, .2f, .9f, 1.f));
        auto text = CCLabelBMFont::create("FC", "bigFont.fnt");
        text->setScale(.5f);
        m_button->addChild(text);
        m_button->setPosition({
            static_cast<float>(Mod::get()->getSavedValue<double>("x", 40.0)),
            static_cast<float>(Mod::get()->getSavedValue<double>("y", 160.0))
        });
        this->addChild(m_button);

        this->setOpen(false);
        this->setTouchEnabled(true);
        return true;
    }

    void refresh(int i) {
        bool on = isOn(KEYS[i]);
        m_rows[i]->setColor(on ? ccColor3B{30, 150, 60} : ccColor3B{60, 60, 60});
        auto str = fmt::format("{}: {}", NAMES[i], on ? "ON" : "OFF");
        m_labels[i]->setString(str.c_str());
        m_labels[i]->setScale(.45f);
    }

    void setOpen(bool open) {
        m_shade->setVisible(open);
        m_panel->setVisible(open);
    }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -10000, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto pos = touch->getLocation();
        m_start = pos;
        m_moved = false;
        m_onButton = ccpDistance(pos, m_button->getPosition()) <= 25.f;
        if (m_onButton) {
            m_offset = m_button->getPosition() - pos;
            return true;
        }
        return m_panel->isVisible();
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto pos = touch->getLocation();
        if (ccpDistance(pos, m_start) > 8.f) m_moved = true;
        if (!m_onButton || !m_moved) return;
        auto win = CCDirector::get()->getWinSize();
        auto target = pos + m_offset;
        target.x = std::clamp(target.x, 21.f, win.width - 21.f);
        target.y = std::clamp(target.y, 21.f, win.height - 21.f);
        m_button->setPosition(target);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent*) override {
        if (m_onButton) {
            if (!m_moved) this->setOpen(!m_panel->isVisible());
            else {
                Mod::get()->setSavedValue<double>("x", m_button->getPositionX());
                Mod::get()->setSavedValue<double>("y", m_button->getPositionY());
            }
            return;
        }
        if (m_moved) return;

        auto local = touch->getLocation() - m_panel->getPosition();
        if (local.x < 0 || local.x > 220 || local.y < 0 || local.y > 190) {
            this->setOpen(false);
            return;
        }
        for (int i = 0; i < 4; i++) {
            float bottom = 120.f - i * 34.f;
            if (local.x >= 10 && local.x <= 210 && local.y >= bottom && local.y <= bottom + 28) {
                Mod::get()->setSavedValue<bool>(KEYS[i], !isOn(KEYS[i]));
                this->refresh(i);
            }
        }
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_onButton = false;
    }

public:
    CREATE_FUNC(CheatOverlay);
};

$on_game(TexturesLoaded) {
    auto overlay = OverlayManager::get();
    if (overlay->getChildByID("cheat-overlay"_spr)) return;
    if (auto node = CheatOverlay::create()) overlay->addChild(node);
}

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike && (isOn("noclip") || isOn("godmode"))) return;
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
        if (PlayLayer::get() && isOn("fly")) {
            double speed = m_fields->holding ? 8.0 : -8.0;
            m_yVelocity = m_isUpsideDown ? -speed : speed;
        }
        PlayerObject::update(dt);
    }
};

class $modify(GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return isOn("unlock") || GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        return isOn("unlock") || GameManager::isColorUnlocked(id, type);
    }
};

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <random>

using namespace geode::prelude;

class $modify(PlayLayer) {
    struct Fields {
        bool m_jumpscareActive = false;
        float m_timer = 0.f;
        float m_checkInterval = 8.f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects))
            return false;

        m_fields->m_checkInterval = Mod::get()->getSettingValue<float>("interval");
        m_fields->m_timer = 0.f;
        m_fields->m_jumpscareActive = false;

        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (!Mod::get()->getSettingValue<bool>("enabled"))
            return;

        if (m_fields->m_jumpscareActive)
            return;

        // nie w pauzie / nie gdy dead
        if (m_isPaused || m_player1->m_isDead)
            return;

        m_fields->m_timer += dt;

        if (m_fields->m_timer >= m_fields->m_checkInterval) {
            m_fields->m_timer = 0.f;
            m_fields->m_checkInterval = Mod::get()->getSettingValue<float>("interval");

            float chance = Mod::get()->getSettingValue<float>("chance");
            // random 0-100
            static std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<float> dist(0.f, 100.f);
            float roll = dist(rng);

            if (roll < chance) {
                doJumpscare();
            }
        }
    }

    void doJumpscare() {
        if (m_fields->m_jumpscareActive)
            return;

        m_fields->m_jumpscareActive = true;

        auto winSize = CCDirector::get()->getWinSize();

        // czarne tło
        auto bg = CCLayerColor::create({0, 0, 0, 255});
        bg->setContentSize(winSize);
        bg->setZOrder(9998);
        bg->setID("jumpscare-bg"_spr);
        this->addChild(bg);

        // obrazek jumpscare
        auto sprite = CCSprite::create("jumpscare.png"_spr);
        if (!sprite) {
            // fallback jak nie ma sprite
            auto label = CCLabelBMFont::create("BOO!", "bigFont.fnt");
            label->setScale(3.f);
            label->setPosition(winSize / 2);
            label->setZOrder(9999);
            label->setID("jumpscare-sprite"_spr);
            this->addChild(label);
            sprite = nullptr;
        } else {
            sprite->setPosition(winSize / 2);
            // skaluj żeby prawie cały ekran
            float scaleX = winSize.width / sprite->getContentSize().width;
            float scaleY = winSize.height / sprite->getContentSize().height;
            float scale = std::max(scaleX, scaleY) * 1.05f;
            sprite->setScale(scale);
            sprite->setZOrder(9999);
            sprite->setID("jumpscare-sprite"_spr);
            this->addChild(sprite);
        }

        // dźwięk (opcjonalny)
        auto fmod = FMODAudioEngine::sharedEngine();
        if (fmod) {
            // próbuje zagrać custom sound, jak nie ma to nic
            fmod->playEffect("jumpscare.mp3"_spr);
        }

        float duration = Mod::get()->getSettingValue<float>("duration");

        // po czasie usuwamy
        this->scheduleOnce([this](float) {
            if (auto node = this->getChildByID("jumpscare-bg"_spr)) {
                node->removeFromParent();
            }
            if (auto node = this->getChildByID("jumpscare-sprite"_spr)) {
                node->removeFromParent();
            }
            m_fields->m_jumpscareActive = false;
        }, duration, "jumpscare-remove"_spr);
    }
};

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <random>
#include "generator.hpp"

using namespace geode::prelude;

class PromptPopup : public Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    TextInput* m_input = nullptr;

    bool init(LevelEditorLayer* editor) {
        if (!Popup::init(380.f, 200.f)) return false;
        m_editor = editor;
        this->setTitle("Prompt GP");

        auto hint = CCLabelBMFont::create("Пример: огонь, сложный, корабль и волна, длинный", "chatFont.fnt");
        hint->setScale(.65f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Center, {0.f, 40.f});

        m_input = TextInput::create(340.f, "Напиши, какой уровень", "chatFont.fnt");
        m_input->setCommonFilter(CommonFilter::Text);
        m_input->setMaxCharCount(120);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, {0.f, 5.f});

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Create"), this, menu_selector(PromptPopup::onCreate)
        );
        m_buttonMenu->addChildAtPosition(button, Anchor::Center, {0.f, -55.f});
        return true;
    }

    void onCreate(CCObject*) {
        std::string prompt = m_input->getString();

        // Строим после самого правого объекта, старое не трогаем
        float right = 0.f;
        for (auto object : CCArrayExt<GameObject*>(m_editor->m_objects))
            right = std::max(right, object->getPositionX());
        int start = std::max(10, int(right / 30.f) + 10);

        auto level = gen::build(gen::parse(prompt), start, std::random_device{}());

        // Триггер цвета фона в начале куска
        auto trigger = typeinfo_cast<EffectGameObject*>(
            m_editor->createObject(899, {start * 30.f - 45.f, 105.f}, false)
        );
        if (trigger) {
            trigger->m_targetColor = 1000;  // канал фона
            trigger->m_triggerTargetColor = ccc3(level.background.r, level.background.g, level.background.b);
            trigger->m_duration = 0.5f;
        }

        for (auto const& o : level.objects)
            m_editor->createObject(o.id, {o.x, o.y}, false);

        Notification::create("Готово: " + level.summary, NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

public:
    static PromptPopup* create(LevelEditorLayer* editor) {
        auto popup = new PromptPopup();
        if (popup->init(editor)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class $modify(PromptPauseLayer, EditorPauseLayer) {
    struct Fields {
        LevelEditorLayer* editor = nullptr;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorPauseLayer::init(layer)) return false;
        m_fields->editor = layer;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Prompt GP"), this, menu_selector(PromptPauseLayer::onPromptGP)
        );
        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({size.width / 2.f, size.height - 22.f});
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onPromptGP(CCObject*) {
        PromptPopup::create(m_fields->editor)->show();
    }
};

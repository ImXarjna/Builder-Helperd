#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

// Stores a single decoration layer sampled from another creator's object
struct StolenDecoLayer {
    int objectID;
    CCPoint offset;
    float scale;
    float rotation;
    int zOrder;
    GLubyte opacity;
};

// Stores the currently captured creator theme (applied when Auto Deco runs)
namespace ThemeStealer {
    inline bool hasTheme = false;
    inline std::vector<StolenDecoLayer> blockLayers;
    inline std::vector<StolenDecoLayer> spikeLayers;
}

// Simple ID helpers for common Geometry Dash object types
namespace AutoDecoIDs {
    constexpr int BLOCK_DEFAULT = 1;
    constexpr int SPIKE_DEFAULT = 8;
    constexpr int YELLOW_PAD = 35;
    constexpr int YELLOW_ORB = 36;
    constexpr int BLOCK_DETAIL_GLOW = 211;
    constexpr int SPIKE_BASE_ACCENT = 1009;
    constexpr int BG_AMBIENT_GLOW = 1888;

    inline bool isBlock(int id) {
        return id == 1 || id == 2 || id == 3 || id == 4 || id == 5 || id == 6 || id == 7;
    }
    inline bool isSpike(int id) {
        return id == 8 || id == 9 || id == 10 || id == 39 || id == 103;
    }
}

// Hook EditorUI to add our Auto Deco, Steal Theme, Layout Generator & Builder Assist buttons
class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        try {
            auto btnSprite = ButtonSprite::create("Auto Deco", "goldFont.fnt", "GJ_button_01.png", 0.7f);
            if (!btnSprite) return true;

            auto autoDecoBtn = CCMenuItemSpriteExtra::create(
                btnSprite, this, menu_selector(AutoDecoEditorUI::onAutoDeco)
            );
            autoDecoBtn->setID("auto-deco-button"_spr);

            auto stealSprite = ButtonSprite::create("Steal Theme", "goldFont.fnt", "GJ_button_04.png", 0.65f);
            auto stealThemeBtn = CCMenuItemSpriteExtra::create(
                stealSprite, this, menu_selector(AutoDecoEditorUI::onStealTheme)
            );
            stealThemeBtn->setID("steal-theme-button"_spr);

            auto layoutSprite = ButtonSprite::create("Gen Layout", "goldFont.fnt", "GJ_button_02.png", 0.65f);
            auto layoutBtn = CCMenuItemSpriteExtra::create(
                layoutSprite, this, menu_selector(AutoDecoEditorUI::onGenerateLayout)
            );
            layoutBtn->setID("generate-layout-button"_spr);

            auto snapSprite = ButtonSprite::create("Snap Grid", "goldFont.fnt", "GJ_button_05.png", 0.65f);
            auto snapBtn = CCMenuItemSpriteExtra::create(
                snapSprite, this, menu_selector(AutoDecoEditorUI::onSnapToGrid)
            );
            snapBtn->setID("snap-grid-button"_spr);

            if (auto targetMenu = this->getChildByID("editor-buttons-menu")) {
                targetMenu->addChild(autoDecoBtn);
                targetMenu->addChild(stealThemeBtn);
                targetMenu->addChild(layoutBtn);
                targetMenu->addChild(snapBtn);
                targetMenu->updateLayout();
            } else {
                auto menu = CCMenu::create();
                auto winSize = CCDirector::get()->getWinSize();
                menu->setPosition({ winSize.width - 70.f, winSize.height - 95.f });
                menu->addChild(autoDecoBtn);
                stealThemeBtn->setPosition({ 0.f, -38.f });
                layoutBtn->setPosition({ 0.f, -76.f });
                snapBtn->setPosition({ 0.f, -114.f });
                menu->addChild(stealThemeBtn);
                menu->addChild(layoutBtn);
                menu->addChild(snapBtn);
                this->addChild(menu, 100);
            }
        } catch (const std::exception& e) {
            log::error("Exception in AutoDecoEditorUI::init: {}", e.what());
        }

        return true;
    }

    GameObject* spawnDeco(int objectID, CCPoint pos, float scale, int zOrder, float opacity = 0.65f, float rotation = 0.f) {
        auto obj = m_editorLayer->createObject(objectID, pos, false);
        if (!obj) return nullptr;
        obj->setScale(scale);
        obj->setRotation(rotation);
        obj->m_zOrder = zOrder;
        obj->setOpacity(static_cast<GLubyte>(255 * opacity));
        return obj;
    }

    void onStealTheme(CCObject* sender) {
        if (!m_editorLayer) return;
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Steal Theme", "Select a <cy>decorated block or spike</c> (along with its deco pieces) to copy its theme!", "OK")->show();
            return;
        }

        GameObject* anchor = nullptr;
        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            if (!obj) continue;
            if (AutoDecoIDs::isBlock(obj->m_objectID) || AutoDecoIDs::isSpike(obj->m_objectID)) {
                anchor = obj;
                break;
            }
        }
        if (!anchor) anchor = static_cast<GameObject*>(selected->objectAtIndex(0));

        const bool anchorIsSpike = AutoDecoIDs::isSpike(anchor->m_objectID);
        auto& targetVec = anchorIsSpike ? ThemeStealer::spikeLayers : ThemeStealer::blockLayers;
        targetVec.clear();

        CCPoint anchorPos = anchor->getPosition();
        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            if (!obj || obj == anchor) continue;
            targetVec.push_back({
                obj->m_objectID,
                { obj->getPosition().x - anchorPos.x, obj->getPosition().y - anchorPos.y },
                obj->getScale(),
                obj->getRotation(),
                obj->m_zOrder - anchor->m_zOrder,
                obj->getOpacity()
            });
        }

        ThemeStealer::hasTheme = !ThemeStealer::blockLayers.empty() || !ThemeStealer::spikeLayers.empty();
        Notification::create(fmt::format("Stole {} {} deco layers!", targetVec.size(), anchorIsSpike ? "spike" : "block"), NotificationIcon::Success, 1.8f)->show();
    }

    void onGenerateLayout(CCObject* sender) {
        if (!m_editorLayer) return;
        try {
            auto camCenter = m_editorLayer->m_objectLayer->convertToNodeSpace(CCDirector::get()->getWinSize() / 2.f);
            float startX = std::round(camCenter.x / 30.f) * 30.f;
            float baseY = std::round(camCenter.y / 30.f) * 30.f;
            auto* created = CCArray::create();
            int currentY = 0;

            for (int i = 0; i < 18; ++i) {
                float x = startX + i * 30.f;
                float y = baseY + currentY * 30.f;
                if (auto* block = m_editorLayer->createObject(AutoDecoIDs::BLOCK_DEFAULT, { x, y }, false)) {
                    created->addObject(block);
                }
                if (i == 4 || i == 11) {
                    if (auto* spike = m_editorLayer->createObject(AutoDecoIDs::SPIKE_DEFAULT, { x, y + 30.f }, false)) created->addObject(spike);
                } else if (i == 7) {
                    if (auto* pad = m_editorLayer->createObject(AutoDecoIDs::YELLOW_PAD, { x, y + 18.f }, false)) created->addObject(pad);
                    currentY = 2;
                } else if (i == 14) {
                    if (auto* orb = m_editorLayer->createObject(AutoDecoIDs::YELLOW_ORB, { x, y + 75.f }, false)) created->addObject(orb);
                    currentY = 0;
                }
            }
            if (created->count() > 0) {
                this->selectObjects(created, true);
                this->updateButtons();
            }
            Notification::create(fmt::format("Generated {} layout objects!", created->count()), NotificationIcon::Success, 1.8f)->show();
        } catch (const std::exception& e) {
            log::error("Exception in onGenerateLayout: {}", e.what());
        }
    }

    void onSnapToGrid(CCObject* sender) {
        if (!m_editorLayer) return;
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Snap Grid", "Select objects first to snap them cleanly to the <cg>30x30</c> editor grid!", "OK")->show();
            return;
        }
        int snapped = 0;
        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            if (!obj) continue;
            auto pos = obj->getPosition();
            obj->setPosition({ std::round(pos.x / 30.f) * 30.f, std::round(pos.y / 30.f) * 30.f });
            snapped++;
        }
        Notification::create(fmt::format("Snapped {} objects to grid!", snapped), NotificationIcon::Success, 1.4f)->show();
    }

    void onAutoDeco(CCObject* sender) {
        if (!m_editorLayer) return;
        try {
            auto selected = this->getSelectedObjects();
            int createdCount = 0;

            if (!selected || selected->count() == 0) {
                auto camCenter = m_editorLayer->m_objectLayer->convertToNodeSpace(CCDirector::get()->getWinSize() / 2.f);
                if (spawnDeco(AutoDecoIDs::BG_AMBIENT_GLOW, camCenter, 3.5f, -5, 0.35f)) createdCount++;
                FLAlertLayer::create("Auto Deco", "No objects selected! Added <cg>1 background glow</c> at the camera center.\nSelect <cy>blocks</c> or <cr>spikes</c> and tap <cg>Auto Deco</c> again.", "OK")->show();
                return;
            }

            std::vector<GameObject*> targets;
            targets.reserve(selected->count());
            for (auto* obj : CCArrayExt<GameObject*>(selected)) {
                if (obj) targets.push_back(obj);
            }

            auto* newlyCreated = CCArray::create();
            for (auto* obj : targets) {
                auto pos = obj->getPosition();
                int id = obj->m_objectID;
                const bool isSpike = AutoDecoIDs::isSpike(id);
                const bool isBlock = AutoDecoIDs::isBlock(id);
                const auto& themeLayers = isSpike ? ThemeStealer::spikeLayers : ThemeStealer::blockLayers;

                if (ThemeStealer::hasTheme && (isSpike || isBlock) && !themeLayers.empty()) {
                    for (const auto& layer : themeLayers) {
                        auto deco = spawnDeco(layer.objectID, { pos.x + layer.offset.x, pos.y + layer.offset.y }, layer.scale, obj->m_zOrder + layer.zOrder, layer.opacity / 255.f, layer.rotation);
                        if (deco) { newlyCreated->addObject(deco); createdCount++; }
                    }
                    continue;
                }

                GameObject* deco = nullptr;
                if (isSpike) deco = spawnDeco(AutoDecoIDs::SPIKE_BASE_ACCENT, { pos.x, pos.y - 6.f }, 0.9f, obj->m_zOrder - 1, 0.75f);
                else if (isBlock) deco = spawnDeco(AutoDecoIDs::BLOCK_DETAIL_GLOW, pos, 1.15f, obj->m_zOrder + 1, 0.55f);
                else deco = spawnDeco(AutoDecoIDs::BG_AMBIENT_GLOW, pos, 1.8f, obj->m_zOrder - 2, 0.30f);

                if (deco) { newlyCreated->addObject(deco); createdCount++; }
            }

            if (createdCount > 0) {
                this->selectObjects(newlyCreated, true);
                this->updateButtons();
            }
            Notification::create(fmt::format("Auto Deco added {} objects!", createdCount), NotificationIcon::Success, 1.6f)->show();
        } catch (const std::exception& e) {
            log::error("Exception in onAutoDeco: {}", e.what());
        }
    }
};

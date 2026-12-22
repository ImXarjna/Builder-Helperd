#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

namespace {
    float getGridSnapSize() {
        auto val = Mod::get()->getSettingValue<int64_t>("grid-snap-size");
        return val > 0 ? static_cast<float>(val) : 30.0f;
    }

    int getLayoutStepCount() {
        auto val = Mod::get()->getSettingValue<int64_t>("layout-step-count");
        return val > 0 ? static_cast<int>(val) : 8;
    }

    int getBaseChannel() {
        return static_cast<int>(Mod::get()->getSettingValue<int64_t>("deco-base-channel"));
    }

    int getDetailChannel() {
        return static_cast<int>(Mod::get()->getSettingValue<int64_t>("deco-detail-channel"));
    }

    bool isAutoUldmEnabled() {
        return Mod::get()->getSettingValue<bool>("auto-uldm");
    }

    bool shouldSkipTriggers() {
        return Mod::get()->getSettingValue<bool>("uldm-skip-triggers");
    }
}

class $modify(BuilderHelperEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        if (isAutoUldmEnabled()) {
            log::info(
                "Builder Helper v0.2.0 aktif | snap={} steps={} baseCh={} detailCh={} skipTriggers={}",
                getGridSnapSize(),
                getLayoutStepCount(),
                getBaseChannel(),
                getDetailChannel(),
                shouldSkipTriggers()
            );
        }

        return true;
    }
};

class $modify(BuilderHelperEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool noConfig) {
        if (!LevelEditorLayer::init(level, noConfig)) {
            return false;
        }

        if (isAutoUldmEnabled()) {
            log::debug("LevelEditorLayer siap untuk Builder Helper (Android64).");
        }

        return true;
    }
};

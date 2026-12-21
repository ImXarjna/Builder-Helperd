#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <cmath>
#include <vector>

using namespace geode::prelude;

namespace BuilderHelper {

enum class RebindTarget {
    None = 0,
    TogglePanel = 1,
    AutoUldm = 2,
};

constexpr int DEFAULT_KEY_TOGGLE_PANEL = 72; // H
constexpr int DEFAULT_KEY_AUTO_ULDM = 85;    // U

struct ThemeSnapshot {
    bool hasSnapshot = false;
    int baseChannel = 1;
    int detailChannel = 2;
    bool useGlow = true;
    std::vector<std::pair<CCPoint, int>> relativeOffsets;
};

ThemeSnapshot& sharedTheme() {
    static ThemeSnapshot snap;
    return snap;
}

struct KeybindConfig {
    int togglePanel = DEFAULT_KEY_TOGGLE_PANEL;
    int runAutoUldm = DEFAULT_KEY_AUTO_ULDM;

    static KeybindConfig load() {
        auto mod = Mod::get();
        int toggleDefault = static_cast<int>(mod->getSettingValue<int64_t>("keybind-toggle-panel"));
        int uldmDefault = static_cast<int>(mod->getSettingValue<int64_t>("keybind-auto-uldm"));

        return KeybindConfig{
            .togglePanel = mod->getSavedValue<int>("custom-key-toggle-panel", toggleDefault > 0 ? toggleDefault : DEFAULT_KEY_TOGGLE_PANEL),
            .runAutoUldm = mod->getSavedValue<int>("custom-key-auto-uldm", uldmDefault > 0 ? uldmDefault : DEFAULT_KEY_AUTO_ULDM),
        };
    }

    static void saveTogglePanel(int code) {
        Mod::get()->setSavedValue("custom-key-toggle-panel", code);
    }

    static void saveAutoUldm(int code) {
        Mod::get()->setSavedValue("custom-key-auto-uldm", code);
    }

    static void resetToDefaults() {
        Mod::get()->setSavedValue("custom-key-toggle-panel", DEFAULT_KEY_TOGGLE_PANEL);
        Mod::get()->setSavedValue("custom-key-auto-uldm", DEFAULT_KEY_AUTO_ULDM);
    }
};

float getGridSize() {
    auto val = Mod::get()->getSettingValue<int64_t>("grid-snap-size");
    return val > 0 ? static_cast<float>(val) : 30.f;
}

std::vector<GameObject*> getSelectedOrAllObjects(EditorUI* ui, LevelEditorLayer* layer) {
    std::vector<GameObject*> out;
    if (ui && ui->m_selectedObjects && ui->m_selectedObjects->count() > 0) {
        for (auto* obj : CCArrayExt<GameObject*>(ui->m_selectedObjects)) {
            if (obj) out.push_back(obj);
        }
        return out;
    }
    if (layer && layer->m_objects) {
        for (auto* obj : CCArrayExt<GameObject

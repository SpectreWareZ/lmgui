#include "lm_core.h"

namespace lm {

namespace {
MenuItem header(const std::string& text) {
    MenuItem it;
    it.type = ItemType::Header;
    it.label = text;
    return it;
}
MenuItem toggle(const std::string& key, const std::string& label, bool def = false) {
    MenuItem it;
    it.type = ItemType::Toggle;
    it.key = key;
    it.label = label;
    it.minValue = 0;
    it.maxValue = 1;
    it.defValue = def ? 1 : 0;
    return it;
}
MenuItem slider(const std::string& key, const std::string& label, int lo, int hi, int def) {
    MenuItem it;
    it.type = ItemType::Seekbar;
    it.key = key;
    it.label = label;
    it.minValue = lo;
    it.maxValue = hi;
    it.defValue = def;
    return it;
}
MenuItem radio(const std::string& key, const std::string& label, std::vector<std::string> opts, int def = 0) {
    MenuItem it;
    it.type = ItemType::Radio;
    it.key = key;
    it.label = label;
    it.options = std::move(opts);
    it.defValue = def;
    it.minValue = 0;
    it.maxValue = it.options.empty() ? 0 : static_cast<int>(it.options.size()) - 1;
    return it;
}
} // namespace

PanelModel buildDefaultModel() {
    PanelModel m;
    m.title = "LM PRO";
    m.subtitle = "by olivia";

    Tab combat;
    combat.index = 0;
    combat.name = "COMBAT";
    combat.icon = "icon_aim.png";
    combat.items = {
        header("AIM ASSIST"),
        toggle("AIM::ENABLE", "Aim Assist", false),
        toggle("AIM::VISIBLE_ONLY", "Visible Check", true),
        slider("AIM::SMOOTH", "Smooth", 1, 20, 8),
        slider("AIM::FOV", "Field of View", 10, 180, 90),
        radio("AIM::TARGET", "Target Bone", {"Head", "Chest", "Nearest"}, 0),
        header("RECOIL"),
        toggle("RECOIL::ENABLE", "No Recoil", false),
        slider("RECOIL::STRENGTH", "Strength", 0, 100, 75),
    };

    Tab visuals;
    visuals.index = 1;
    visuals.name = "VISUALS";
    visuals.icon = "icon_esp.png";
    visuals.items = {
        header("ESP"),
        toggle("ESP::ENABLE", "ESP Master", false),
        toggle("ESP::BOX", "Box", true),
        toggle("ESP::LINE", "Snaplines", false),
        toggle("ESP::NAME", "Name", true),
        toggle("ESP::HEALTH", "Health Bar", true),
        toggle("ESP::DISTANCE", "Distance", false),
        slider("ESP::MAX_DIST", "Max Distance", 50, 500, 250),
    };

    Tab memory;
    memory.index = 2;
    memory.name = "MEMORY";
    memory.icon = "icon_mem.png";
    memory.items = {
        header("TUNING"),
        toggle("MEM::NO_FOG", "No Fog", false),
        toggle("MEM::NO_SHAKE", "No Shake", false),
        toggle("MEM::FAST_EXIT", "Instant Exit", false),
        slider("MEM::FOV", "World FOV", 60, 120, 90),
    };

    Tab settings;
    settings.index = 3;
    settings.name = "SETTINGS";
    settings.icon = "icon_set.png";
    settings.items = {
        header("MENU"),
        slider("MENU::ALPHA", "Panel Opacity", 40, 100, 92),
        slider("MENU::SCALE", "UI Scale", 70, 130, 100),
        radio("MENU::THEME", "Theme", {"Cyber", "Midnight", "Emerald"}, 0),
        toggle("MENU::SOUND", "Click Sound", false),
        toggle("MENU::HIDE_ICON", "Hide Floating Icon", false),
    };

    m.tabs = {std::move(combat), std::move(visuals), std::move(memory), std::move(settings)};
    return m;
}

void applyModelDefaults(const PanelModel& model, State& st) {
    for (const auto& tab : model.tabs) {
        for (const auto& it : tab.items) {
            if (it.key.empty()) continue;
            if (st.values.find(it.key) == st.values.end()) {
                st.values[it.key] = it.defValue;
            }
        }
    }
}

void pushAllToSink(const PanelModel& model, const State& st, ConfigSink& sink) {
    for (const auto& tab : model.tabs) {
        for (const auto& it : tab.items) {
            if (it.key.empty()) continue;
            auto found = st.values.find(it.key);
            const int v = found == st.values.end() ? it.defValue : found->second;
            switch (it.type) {
                case ItemType::Toggle: sink.onToggle(it.key, v != 0); break;
                case ItemType::Seekbar: sink.onSlider(it.key, v); break;
                case ItemType::Radio: sink.onRadio(it.key, v); break;
                default: break;
            }
        }
    }
}

} // namespace lm

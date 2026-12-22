#include "lm_core.h"

namespace lm {

namespace {
MenuItem header(const std::string& text, const std::string& icon = std::string()) {
    MenuItem it;
    it.type = ItemType::Header;
    it.label = text;
    it.icon = icon;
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
MenuItem toggleDesc(const std::string& key, const std::string& label,
                    const std::string& description, bool def = false) {
    MenuItem it = toggle(key, label, def);
    it.description = description;
    return it;
}
MenuItem colorPicker(const std::string& key, const std::string& label) {
    MenuItem it;
    it.type = ItemType::ColorPicker;
    it.key = key;
    it.label = label;
    return it;
}
MenuItem button(const std::string& key, const std::string& label) {
    MenuItem it;
    it.type = ItemType::Button;
    it.key = key;
    it.label = label;
    return it;
}
MenuItem adv(MenuItem it) {
    it.advanced = true;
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
    m.title = std::string("LM PRO ");
    m.title += kLmVersion;
    m.subtitle = std::string(kGameName) + " " + kGameVersion;

    Tab combat;
    combat.index = 0;
    combat.name = "COMBAT";
    combat.icon = "icon_target.png";
    combat.items = {
        header("AIM ASSIST", "icon_target.png"),
        toggle("AIM::ENABLE", "Aim Assist", false),
        slider("AIM::SMOOTH", "Smooth", 1, 20, 8),
        slider("AIM::FOV", "Field of View", 10, 180, 90),
        radio("AIM::TARGET", "Target Bone", {"Head", "Chest", "Nearest"}, 0),
        header("AIM HUD", "icon_crosshair.png"),
        toggle("AIM::SHOW_FOV", "Show FOV Circle", true),
    };

    Tab visuals;
    visuals.index = 1;
    visuals.name = "VISUALS";
    visuals.icon = "icon_eye.png";
    visuals.items = {
        header("ESP", "icon_eye.png"),
        toggle("ESP::ENABLE", "ESP Master", true),
        toggle("ESP::BOX", "Box", true),
        toggle("ESP::LINE", "Snaplines", false),
        toggle("ESP::NAME", "Name", true),
        toggle("ESP::HEALTH", "Health Bar", true),
        toggle("ESP::DISTANCE", "Distance", true),
        slider("ESP::MAX_DIST", "Max Distance", 50, 500, 250),
    };

    Tab hud;
    hud.index = 2;
    hud.name = "HUD";
    hud.icon = "icon_hud.png";
    hud.items = {
        header("SCREEN HUD", "icon_hud.png"),
        toggle("HUD::FPS", "Game FPS", true),
        toggle("HUD::ENEMIES", "Enemy Count", true),
        toggle("HUD::CROSSHAIR", "Crosshair", false),
        toggle("HUD::WATERMARK", "Version Watermark", true),
        header("PANEL", "icon_lock.png"),
        toggle("MENU::LOCK", "Lock Panel", false),
    };

    Tab style;
    style.index = 3;
    style.name = "STYLE";
    style.icon = "icon_palette.png";
    style.items = {
        header("THEME", "icon_layers.png"),
        radio("MENU::THEME", "Theme",
              {"Lime", "Ice", "Emerald", "Violet", "Sunset", "Rose", "Gold", "Mono"}, 7),
        adv(header("ACCENT", "icon_palette.png")),
        adv(toggleDesc("MENU::ACCENT_CUSTOM", "Custom Accent",
                       "Use your own accent instead of the theme color", false)),
        adv(colorPicker("MENU::ACCENT_COLOR", "Accent Color")),
        adv(slider("MENU::ACCENT_R", "Accent Red", 0, 255, 163)),
        adv(slider("MENU::ACCENT_G", "Accent Green", 0, 255, 255)),
        adv(slider("MENU::ACCENT_B", "Accent Blue", 0, 255, 27)),
        adv(header("EFFECTS", "icon_sparkles.png")),
        adv(toggle("MENU::BG_ANIM", "Animated Background", false)),
        adv(slider("MENU::BG_SPEED", "Background Speed", 0, 100, 55)),
        adv(radio("MENU::ANIM_QUALITY", "Animation Quality", {"Low", "Medium", "High"}, 0)),
        adv(radio("MENU::BG_QUALITY", "Background Effects", {"Off", "Low", "Medium", "High"}, 0)),
        adv(header("PRESET", "icon_file.png")),
        adv(button("MENU::SAVE_PRESET", "Save Theme Preset")),
        adv(button("MENU::LOAD_PRESET", "Load Theme Preset")),
    };

    Tab settings;
    settings.index = 4;
    settings.name = "SETTINGS";
    settings.icon = "icon_set.png";
    settings.items = {
        header("WINDOW", "icon_hud.png"),
        toggleDesc("MENU::SIMPLE_UI", "Simple Mode",
                   "Show only the controls you need every day", true),
        slider("MENU::ALPHA", "Window Transparency", 40, 100, 92),
        slider("MENU::SCALE", "UI Scale", 70, 130, 100),
        toggle("MENU::LOCK", "Lock Panel", false),
        button("MENU::RESET", "Reset All Settings"),
        header("ABOUT", "icon_info.png"),
        header(std::string("LM PRO v") + kLmVersion + "  ·  " + kGameName + " " + kGameVersion),
    };

    m.tabs = {std::move(combat), std::move(visuals), std::move(hud), std::move(style),
              std::move(settings)};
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
                default: break; // Header / Button carry no value
            }
        }
    }
}

} // namespace lm

#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace lm {

constexpr const char* kLmVersion = "2.7.1";
constexpr const char* kGameName = "WORLD WAR HEROES";
constexpr const char* kGameVersion = "1.58.0";

enum class ItemType : int {
    Header = 1,
    Toggle = 2,
    Seekbar = 3,
    Radio = 4,
    Button = 5,
    ColorPicker = 6,
};

struct MenuItem {
    ItemType type = ItemType::Toggle;
    std::string key;
    std::string label;
    std::string section;
    std::string icon;   // optional asset name for section headers
    std::string description; // optional secondary line under a toggle
    bool advanced = false;   // hidden while Simple Mode is on
    std::vector<std::string> options;
    int  minValue = 0;
    int  maxValue = 100;
    int  defValue = 0;
    int  valueIndex = 0;
};

struct Tab {
    int index = 0;
    std::string name;
    std::string icon; // asset name, e.g. "icon_aim.png"
    std::vector<MenuItem> items;
};

struct PanelModel {
    std::string title = "LM PRO";
    std::string subtitle = "v1.0.0";
    std::vector<Tab> tabs;
};

// Value transport: the host app implements this to push values to its engine.
class ConfigSink {
public:
    virtual ~ConfigSink() = default;
    virtual void onToggle(const std::string& key, bool enabled) = 0;
    virtual void onSlider(const std::string& key, int value) = 0;
    virtual void onRadio(const std::string& key, int index) = 0;
    virtual bool getToggle(const std::string& key) const = 0;
    virtual int  getSlider(const std::string& key, int def) const = 0;
    virtual int  getRadio(const std::string& key, int def) const = 0;
};

struct State {
    std::unordered_map<std::string, int> values;
};

PanelModel buildDefaultModel();
void applyModelDefaults(const PanelModel& model, State& st);
void pushAllToSink(const PanelModel& model, const State& st, ConfigSink& sink);

} // namespace lm

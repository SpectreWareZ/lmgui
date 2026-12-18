package com.lm.gui;

public interface LmBridge {
    void onToggle(String key, boolean enabled);
    void onSlider(String key, int value);
    void onRadio(String key, int index);
}

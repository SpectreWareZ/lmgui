#pragma once
#include "lm_core.h"
#include "lm_ui.h"
#include <android/native_window.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace lm {

void diagWrite(const char* msg);

struct TouchEvent {
    float x;
    float y;
    int action;   // 0 down, 1 up, 2 move
};

class Overlay {
public:
    Overlay();
    ~Overlay();

    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;

    bool start(ANativeWindow* window, float density);
    void stop();
    bool running() const { return running_; }

    void pushTouch(const TouchEvent& ev);
    void uploadTexture(const std::string& name, int width, int height, const void* rgba, int stride);

    void setSink(ConfigSink* sink) { sink_ = sink; }
    void setPaths(const std::string& fontPath, const std::string& presetPath) {
        fontPath_ = fontPath;
        presetPath_ = presetPath;
    }
    Ui* ui() { return ui_.get(); }

private:
    void renderLoop();
    void handleInput();

    ANativeWindow* window_ = nullptr;
    float density_ = 1.0f;
    std::thread thread_;
    std::atomic<bool> running_{false};
    std::mutex eventMutex_;
    std::vector<TouchEvent> events_;
    std::mutex pendingTexMutex_;
    struct PendingTex {
        std::string name;
        int width;
        int height;
        std::vector<uint8_t> pixels;
    };
    std::vector<PendingTex> pendingTex_;
    Textures textures_;
    std::unique_ptr<Ui> ui_;
    ConfigSink* sink_ = nullptr;
    std::string fontPath_;
    std::string presetPath_;
    unsigned eglProgram_ = 0;
};

} // namespace lm

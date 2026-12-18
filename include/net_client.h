// net_client.h — overlay-side client for the WWH module abstract socket.
#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "wwh_bridge.h"

namespace lm {

class NetClient {
public:
    static NetClient& Instance();

    void start();
    void stop();

    // Called from the UI thread when a control changes.
    void onConfigChanged(const std::string& key, int value);

    std::vector<wwh::EspEntry> snapshot(uint32_t* seqOut = nullptr);
    // Zero-copy-friendly variant: reuses the caller's vector capacity.
    void snapshotInto(std::vector<wwh::EspEntry>& out, uint32_t* seqOut = nullptr);
    bool connected() const { return connected_.load(); }
    // Rendered FPS reported by the game side (UnityEngine.Time.frameCount).
    // 0 when the module has not produced a sample yet.
    float realFps() const;
    // Vertical FOV reported with the frame; 0 when unavailable.
    float fovY() const;

private:
    NetClient();
    ~NetClient();
    NetClient(const NetClient&) = delete;
    NetClient& operator=(const NetClient&) = delete;

    void threadLoop();
    void rebuildConfigLocked();

    std::thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
    std::atomic<bool> dirty_{true};
    std::atomic<uint32_t> realFpsBits_{0};  // packed fps/fov word from frame.pad
    std::atomic<uint32_t> fovBits_{0};
    int fd_ = -1;

    std::mutex cfgMutex_;
    std::unordered_map<std::string, int> values_;
    wwh::ModConfig cfg_{};

    std::mutex frameMutex_;
    std::vector<wwh::EspEntry> entries_;
    uint32_t frameSeq_ = 0;
};

} // namespace lm

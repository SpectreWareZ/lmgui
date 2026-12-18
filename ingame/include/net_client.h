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
    bool connected() const { return connected_.load(); }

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
    int fd_ = -1;

    std::mutex cfgMutex_;
    std::unordered_map<std::string, int> values_;
    wwh::ModConfig cfg_{};

    std::mutex frameMutex_;
    std::vector<wwh::EspEntry> entries_;
    uint32_t frameSeq_ = 0;
};

} // namespace lm

#include "net_client.h"
#include "diag.h"

#include <android/log.h>
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define LOG_TAG "LMGUI"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace lm {

namespace {


int ClampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

int ConnectModule() {
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return -1;

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::memcpy(addr.sun_path, WWH_SOCKET_NAME, WWH_SOCKET_NAME_LEN);
    const socklen_t len = static_cast<socklen_t>(
        offsetof(sockaddr_un, sun_path) + WWH_SOCKET_NAME_LEN);

    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), len) != 0) {
        close(fd);
        return -1;
    }

    timeval rtv{};
    rtv.tv_sec = 0;
    rtv.tv_usec = 400000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &rtv, sizeof(rtv));

    timeval stv{};
    stv.tv_sec = 0;
    stv.tv_usec = 200000;
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &stv, sizeof(stv));
    return fd;
}

bool ReadFull(int fd, void* buf, size_t len) {
    auto* p = static_cast<uint8_t*>(buf);
    size_t got = 0;
    while (got < len) {
        const ssize_t n = recv(fd, p + got, len - got, 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            return false;
        }
        got += static_cast<size_t>(n);
    }
    return true;
}

bool SendFull(int fd, const void* buf, size_t len) {
    const auto* p = static_cast<const uint8_t*>(buf);
    size_t sent = 0;
    while (sent < len) {
        const ssize_t n = send(fd, p + sent, len - sent, MSG_NOSIGNAL);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

} // namespace

NetClient& NetClient::Instance() {
    static NetClient inst;
    return inst;
}

NetClient::NetClient() {
    std::lock_guard<std::mutex> lock(cfgMutex_);
    values_["AIM::ENABLE"] = 0;
    values_["AIM::TARGET"] = 0;
    values_["AIM::FOV"] = 90;
    values_["AIM::SMOOTH"] = 8;
    values_["AIM::MAX_DIST"] = 300;
    rebuildConfigLocked();
}

NetClient::~NetClient() {
    stop();
}

void NetClient::start() {
    if (running_.exchange(true)) return;
    thread_ = std::thread(&NetClient::threadLoop, this);
}

void NetClient::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    connected_.store(false);
    realFpsBits_.store(0);
    fovBits_.store(0);
}

void NetClient::onConfigChanged(const std::string& key, int value) {
    std::lock_guard<std::mutex> lock(cfgMutex_);
    values_[key] = value;
    rebuildConfigLocked();
    dirty_.store(true);
}

void NetClient::rebuildConfigLocked() {
    auto val = [this](const char* k, int def) {
        auto it = values_.find(k);
        return it == values_.end() ? def : it->second;
    };
    cfg_.magic = wwh::kCfgMagic;
    cfg_.seq = 0;
    cfg_.aimEnable = val("AIM::ENABLE", 0) != 0 ? 1 : 0;
    cfg_.aimTarget = static_cast<uint8_t>(ClampInt(val("AIM::TARGET", 0), 0, 2));
    cfg_.aimVisible = 0;
    cfg_.aimFov = ClampInt(val("AIM::FOV", 90), 5, 180);
    cfg_.aimSmooth = ClampInt(val("AIM::SMOOTH", 8), 1, 20);
    cfg_.aimMaxDist = static_cast<uint16_t>(ClampInt(val("AIM::MAX_DIST", 300), 0, 2000));
}

void NetClient::threadLoop() {
    while (running_.load()) {
        if (fd_ < 0) {
            fd_ = ConnectModule();
            if (fd_ < 0) {
                connected_.store(false);
                realFpsBits_.store(0);
                fovBits_.store(0);
                // Retry at 4 Hz: one sleep instead of 20 small wakeups.
                for (int i = 0; i < 4 && running_.load(); ++i) usleep(50000);
                continue;
            }
            connected_.store(true);
            dirty_.store(true);
            LOGI("bridge connected");
            wwh_log("net_client: connected");
        }

        // 1) Read one frame if available.
        pollfd pfd{fd_, POLLIN, 0};
        const int pr = poll(&pfd, 1, 16);
        if (pr > 0) {
            if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
                close(fd_);
                fd_ = -1;
                connected_.store(false); realFpsBits_.store(0);
                continue;
            }
            if (pfd.revents & POLLIN) {
                wwh::EspFrame frame{};
                if (!ReadFull(fd_, &frame, sizeof(frame)) || frame.magic != wwh::kEspMagic) {
                    close(fd_);
                    fd_ = -1;
                    connected_.store(false);
                    realFpsBits_.store(0);
                    fovBits_.store(0);
                    continue;
                }
                const uint32_t count = frame.count > static_cast<uint32_t>(wwh::kMaxEsp)
                                           ? static_cast<uint32_t>(wwh::kMaxEsp)
                                           : frame.count;
                {
                    std::lock_guard<std::mutex> lock(frameMutex_);
                    entries_.assign(frame.entries, frame.entries + count);
                    frameSeq_ = frame.seq;
                }
                realFpsBits_.store(wwh::PackFrameInfo(wwh::UnpackFrameFps(frame.pad), 0.0f));
                fovBits_.store(wwh::PackFrameInfo(0.0f, wwh::UnpackFrameFov(frame.pad)));
            }
        }

        // 2) Push the latest config when it changed (or right after connect).
        if (dirty_.exchange(false)) {
            wwh::ModConfig cfg{};
            {
                std::lock_guard<std::mutex> lock(cfgMutex_);
                cfg = cfg_;
            }
            if (!SendFull(fd_, &cfg, sizeof(cfg))) {
                close(fd_);
                fd_ = -1;
                connected_.store(false);
                realFpsBits_.store(0);
                fovBits_.store(0);
            }
        }
    }
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

std::vector<wwh::EspEntry> NetClient::snapshot(uint32_t* seqOut) {
    std::lock_guard<std::mutex> lock(frameMutex_);
    if (seqOut) *seqOut = frameSeq_;
    return entries_;
}

void NetClient::snapshotInto(std::vector<wwh::EspEntry>& out, uint32_t* seqOut) {
    std::lock_guard<std::mutex> lock(frameMutex_);
    if (seqOut) *seqOut = frameSeq_;
    out.assign(entries_.begin(), entries_.end());
}

float NetClient::realFps() const {
    const float v = wwh::UnpackFrameFps(realFpsBits_.load());
    return (v > 0.5f && v < 1000.0f) ? v : 0.0f;
}

float NetClient::fovY() const {
    const float v = wwh::UnpackFrameFov(fovBits_.load());
    return (v > 1.0f && v < 179.0f) ? v : 0.0f;
}

} // namespace lm

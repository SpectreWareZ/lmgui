#include "net.h"

#include <android/log.h>
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "wwhmod", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "wwhmod", __VA_ARGS__)

namespace wwh {

namespace {

int g_clientFd = -1;
pthread_mutex_t g_clientMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t g_configMutex = PTHREAD_MUTEX_INITIALIZER;
ModConfig g_config{};

void SetClientFd(int fd) {
    pthread_mutex_lock(&g_clientMutex);
    const int old = g_clientFd;
    g_clientFd = fd;
    pthread_mutex_unlock(&g_clientMutex);
    if (old >= 0 && old != fd) shutdown(old, SHUT_RDWR);
}

void ConfigureDefaults() {
    memset(&g_config, 0, sizeof(g_config));
    g_config.magic = kCfgMagic;
    g_config.aimEnable = 0;
    g_config.aimTarget = 0;
    g_config.aimFov = 90;
    g_config.aimSmooth = 8;
}

void* ConfigReader(void* arg) {
    const int fd = static_cast<int>(reinterpret_cast<intptr_t>(arg));
    ModConfig cfg{};
    while (true) {
        pollfd pfd{fd, POLLIN, 0};
        const int pr = poll(&pfd, 1, 200);
        if (pr <= 0) {
            if (pr < 0 && errno != EINTR) break;
            continue;
        }
        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) break;
        if (!(pfd.revents & POLLIN)) continue;

        uint8_t buf[sizeof(ModConfig)];
        size_t got = 0;
        while (got < sizeof(buf)) {
            const ssize_t n = recv(fd, buf + got, sizeof(buf) - got, 0);
            if (n <= 0) {
                if (n < 0 && errno == EINTR) continue;
                goto done;
            }
            got += static_cast<size_t>(n);
        }
        memcpy(&cfg, buf, sizeof(cfg));
        if (cfg.magic != kCfgMagic) continue;
        pthread_mutex_lock(&g_configMutex);
        const uint32_t seq = g_config.seq;
        g_config = cfg;
        g_config.seq = seq + 1;
        pthread_mutex_unlock(&g_configMutex);
    }
done:
    // Only clear the client slot if the worker has not already replaced it.
    pthread_mutex_lock(&g_clientMutex);
    if (g_clientFd == fd) g_clientFd = -1;
    pthread_mutex_unlock(&g_clientMutex);
    close(fd);
    return nullptr;
}

void* AcceptLoop(void* arg) {
    const int srv = static_cast<int>(reinterpret_cast<intptr_t>(arg));
    while (true) {
        const int cfd = accept4(srv, nullptr, nullptr, SOCK_CLOEXEC);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            usleep(50000);
            continue;
        }
        // Never let a stalled overlay block the game-side worker for long:
        // a timed-out partial send drops the client so the stream resyncs.
        timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = 200000;
        setsockopt(cfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

        // Optional: one client at a time; a reconnect replaces the old socket.
        SetClientFd(cfd);
        pthread_t th;
        if (pthread_create(&th, nullptr, ConfigReader,
                           reinterpret_cast<void*>(static_cast<intptr_t>(cfd))) == 0) {
            pthread_detach(th);
        } else {
            close(cfd);
            SetClientFd(-1);
        }
    }
    return nullptr;
}

} // namespace

bool NetServe() {
    ConfigureDefaults();

    const int srv = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (srv < 0) {
        LOGE("socket() failed: %d", errno);
        return false;
    }
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, WWH_SOCKET_NAME, WWH_SOCKET_NAME_LEN);
    const socklen_t len = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + WWH_SOCKET_NAME_LEN);
    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), len) != 0) {
        LOGE("bind() failed: %d", errno);
        close(srv);
        return false;
    }
    if (listen(srv, 2) != 0) {
        LOGE("listen() failed: %d", errno);
        close(srv);
        return false;
    }

    pthread_t th;
    if (pthread_create(&th, nullptr, AcceptLoop,
                       reinterpret_cast<void*>(static_cast<intptr_t>(srv))) != 0) {
        LOGE("pthread_create accept failed");
        close(srv);
        return false;
    }
    pthread_detach(th);
    LOGI("bridge listening on abstract socket");
    return true;
}

void NetSendFrame(const EspFrame& frame) {
    int fd;
    pthread_mutex_lock(&g_clientMutex);
    fd = g_clientFd;
    pthread_mutex_unlock(&g_clientMutex);
    if (fd < 0) return;

    const uint8_t* p = reinterpret_cast<const uint8_t*>(&frame);
    size_t left = sizeof(frame);
    while (left > 0) {
        const ssize_t n = send(fd, p, left, MSG_NOSIGNAL);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            SetClientFd(-1);
            return;
        }
        p += n;
        left -= static_cast<size_t>(n);
    }
}

void GetConfig(ModConfig* out) {
    pthread_mutex_lock(&g_configMutex);
    *out = g_config;
    pthread_mutex_unlock(&g_configMutex);
}

} // namespace wwh

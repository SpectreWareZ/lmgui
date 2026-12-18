// ingame/main.cpp — libmain.so wrapper for the fully in-game LMG mod menu.
//
// Chain-loads the original Unity loader (libmain_orig.so) from JNI_OnLoad,
// starts the game-side ESP/aimbot worker, and asks the injected Java helper
// (com.lm.gui.WwhHost, shipped as classes15.dex in base.apk) to mount the
// transparent LMGUI SurfaceView inside the game's own activity window.
#include <android/log.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <jni.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "aim.h"
#include "entity.h"
#include "esp.h"
#include "il2cpp_api.h"
#include "net.h"

namespace lm {
void SetJavaVm(JavaVM* vm);
}
#include "diag.h"
#include "guard.h"
#include <signal.h>
#include <stdio.h>

#define LOG_TAG "wwhmod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

double NowMs() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

void* WorkerEntry(void*) {
    // Arm fault recovery before the first il2cpp call.
    GuardInstall();
    wwh_log("worker: guard armed");
    bool ready = false;
    for (int i = 0; i < 900; ++i) {
        if (Il2cppInit()) {
            ready = true;
            LOGI("il2cpp ready after %d polls", i);
            wwh_log("worker: il2cpp ready after %d polls", i);
            break;
        }
        if (i < 5 || i % 20 == 0) wwh_log("worker: wait il2cpp poll=%d", i);
        usleep(100000);
    }
    if (!ready) {
        LOGE("il2cpp never became ready; worker exiting");
        wwh_log("worker: il2cpp NEVER ready");
        return nullptr;
    }

    Il2cppAttachThread();
    wwh_log("worker: attached");
    if (!wwh::NetServe()) {
        LOGE("net bind failed (already serving?)");
        wwh_log("worker: net bind failed");
    } else {
        wwh_log("worker: net serve up");
    }

    static wwh::EspFrame frame;
    static wwh::WorldSnapshot ws;
    uint32_t seq = 0;
    double lastRefresh = 0.0;
    double lastSend = 0.0;
    double lastTick = NowMs();

    for (;;) {
        const double now = NowMs();

        static bool loggedSnap = false;
        static int loops = 0;
        if (now - lastRefresh >= 1000.0) {
            wwh::RefreshPlayerList();
            lastRefresh = now;
            if (loops < 20) wwh_log("worker: refresh players loop=%d", loops);
        }

        if (now - lastSend >= 16.0) {
            const bool ok = wwh::BuildWorldSnapshot(&ws);
            memset(&frame, 0, sizeof(frame));
            frame.magic = wwh::kEspMagic;
            frame.seq = seq++;
            if (ok) {
                wwh::BuildEspFrame(ws, &frame);
            } else {
                frame.count = 0;
            }
            wwh::NetSendFrame(frame);
            lastSend = now;
            static int lastOk = -1;
            static uint32_t lastCount = 0xffffffffu;
            static void* lastCam = (void*)1;
            const int okv = ok ? 1 : 0;
            if (okv != lastOk || frame.count != lastCount || ws.camera != lastCam) {
                wwh_log("worker: snapshot ok=%d count=%u cam=%p fpc=%p local=%p",
                        okv, frame.count, ws.camera, ws.localFpc, ws.localPlayer);
                lastOk = okv;
                lastCount = frame.count;
                lastCam = ws.camera;
            }
            (void)loggedSnap;
            loops++;

            if (ok) {
                wwh::ModConfig cfg{};
                wwh::GetConfig(&cfg);
                double dt = (now - lastTick) / 1000.0;
                lastTick = now;
                if (dt > 0.05) dt = 0.05;
                wwh::AimTick(ws, cfg, static_cast<float>(dt));
            } else {
                lastTick = now;
            }
        }
        usleep(4000);
    }
    return nullptr;
}

void* OpenOriginal(JavaVM* vm, jint* versionOut) {
    void* handle = nullptr;
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(&OpenOriginal), &info) != 0 && info.dli_fname) {
        char path[512];
        const char* slash = strrchr(info.dli_fname, '/');
        if (slash) {
            const size_t dirLen = static_cast<size_t>(slash - info.dli_fname + 1);
            if (dirLen + 16 < sizeof(path)) {
                memcpy(path, info.dli_fname, dirLen);
                strcpy(path + dirLen, "libmain_orig.so");
                handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
                if (!handle) LOGE("dlopen(%s): %s", path, dlerror());
            }
        }
    }
    if (!handle) {
        handle = dlopen("libmain_orig.so", RTLD_NOW | RTLD_LOCAL);
        if (!handle) LOGE("dlopen(libmain_orig.so): %s", dlerror());
    }
    if (!handle) return nullptr;

    using OnLoad = jint (*)(JavaVM*, void*);
    OnLoad orig = reinterpret_cast<OnLoad>(dlsym(handle, "JNI_OnLoad"));
    if (!orig) {
        LOGE("libmain_orig.so has no JNI_OnLoad");
        return handle;
    }
    const jint v = orig(vm, nullptr);
    if (versionOut) *versionOut = v;
    LOGI("original JNI_OnLoad returned 0x%x", static_cast<unsigned>(v));
    return handle;
}

void SignalHandler(int sig, siginfo_t* info, void*) {
    char buf[160];
    int n = snprintf(buf, sizeof(buf), "!!! CRASH signal=%d addr=%p\n", sig, info ? info->si_addr : nullptr);
    if (n > 0) {
        int fd = open("/storage/emulated/0/Android/media/com.gamedevltd.wwh/wwh_diag.txt",
                      O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0666);
        if (fd >= 0) {
            ssize_t ignored = write(fd, buf, static_cast<size_t>(n));
            (void)ignored;
            close(fd);
        }
    }
    struct sigaction sa{};
    sa.sa_handler = SIG_DFL;
    sigaction(sig, &sa, nullptr);
    raise(sig);
}

void InstallCrashHandler() {
    struct sigaction sa{};
    sa.sa_sigaction = SignalHandler;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
    sigaction(SIGILL, &sa, nullptr);
}

} // namespace


namespace {

void LogJniException(JNIEnv* env, const char* where) {
    if (!env || !env->ExceptionCheck()) return;
    env->ExceptionDescribe();
    env->ExceptionClear();
    wwh_log("JNI exception at %s (cleared)", where);
}

void StartHost(JNIEnv* env) {
    if (!env) { wwh_log("StartHost: env=null"); return; }
    jclass cls = env->FindClass("com/lm/gui/WwhHost");
    if (!cls) {
        LogJniException(env, "FindClass WwhHost");
        wwh_log("StartHost: FindClass WwhHost failed");
        return;
    }
    jmethodID install = env->GetStaticMethodID(cls, "install", "()V");
    if (!install) {
        LogJniException(env, "GetStaticMethodID install");
        wwh_log("StartHost: install method missing");
        env->DeleteLocalRef(cls);
        return;
    }
    env->CallStaticVoidMethod(cls, install);
    if (env->ExceptionCheck()) {
        LogJniException(env, "Call WwhHost.install");
    } else {
        wwh_log("StartHost: WwhHost.install scheduled");
    }
    env->DeleteLocalRef(cls);
}

} // namespace

extern "C" __attribute__((visibility("default")))
jint JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)reserved;
    InstallCrashHandler();
    wwh_log("JNI_OnLoad enter vm=%p", (void*)vm);
    if (vm) lm::SetJavaVm(vm);
    jint origVersion = JNI_VERSION_1_6;
    void* orig = OpenOriginal(vm, &origVersion);
    wwh_log("JNI_OnLoad orig handle=%p version=0x%x", orig, (unsigned)origVersion);

    JNIEnv* env = nullptr;
    if (vm && vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK) {
        StartHost(env);
    } else {
        wwh_log("JNI_OnLoad: no JNIEnv for host install");
    }

    pthread_t th;
    if (pthread_create(&th, nullptr, WorkerEntry, nullptr) == 0) {
        pthread_detach(th);
        LOGI("worker thread started");
    } else {
        LOGE("pthread_create worker failed");
    }
    return origVersion;
}

#include "il2cpp_api.h"
#include "diag.h"
#include "guard.h"

#include <android/log.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define LOG_TAG "wwhmod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

Il2CppApi g_il2{};

void* g_klassNetworkPlayer = nullptr;
void* g_klassLocalHolder = nullptr;
void* g_klassFpc = nullptr;
void* g_klassTransform = nullptr;
void* g_klassCamera = nullptr;
void* g_klassComponent = nullptr;
void* g_klassGameObject = nullptr;
void* g_klassObject = nullptr;
void* g_klassPlayerList = nullptr;

const void* g_miTransformGetPos = nullptr;
const void* g_miTransformGetRot = nullptr;
const void* g_miTransformSetRot = nullptr;
const void* g_miCameraGetMain = nullptr;
const void* g_miCameraGetFov = nullptr;
const void* g_miCameraGetAspect = nullptr;
const void* g_miComponentGetTransform = nullptr;
const void* g_miFindObjectsOfType = nullptr;

bool g_threadAttached = false;

namespace {

template <typename T>
bool Sym(const char* name, T* out) {
    void* p = dlsym(g_il2.handle, name);
    if (!p) {
        LOGE("missing symbol %s", name);
        return false;
    }
    *out = reinterpret_cast<T>(p);
    return true;
}

bool ResolveSymbols() {
    bool ok = true;
    ok &= Sym("il2cpp_domain_get", &g_il2.domain_get);
    ok &= Sym("il2cpp_domain_get_assemblies", &g_il2.domain_get_assemblies);
    ok &= Sym("il2cpp_assembly_get_image", &g_il2.assembly_get_image);
    ok &= Sym("il2cpp_image_get_name", &g_il2.image_get_name);
    ok &= Sym("il2cpp_class_from_name", &g_il2.class_from_name);
    ok &= Sym("il2cpp_class_get_method_from_name", &g_il2.class_get_method_from_name);
    ok &= Sym("il2cpp_class_get_field_from_name", &g_il2.class_get_field_from_name);
    ok &= Sym("il2cpp_field_get_offset", &g_il2.field_get_offset);
    ok &= Sym("il2cpp_class_get_type", &g_il2.class_get_type);
    ok &= Sym("il2cpp_type_get_object", &g_il2.type_get_object);
    ok &= Sym("il2cpp_class_get_static_field_data", &g_il2.class_get_static_field_data);
    ok &= Sym("il2cpp_thread_attach", &g_il2.thread_attach);
    ok &= Sym("il2cpp_object_get_class", &g_il2.object_get_class);
    ok &= Sym("il2cpp_class_get_name", &g_il2.class_get_name);
    ok &= Sym("il2cpp_gc_foreach_heap", &g_il2.gc_foreach_heap);
    ok &= Sym("il2cpp_stop_gc_world", &g_il2.stop_gc_world);
    ok &= Sym("il2cpp_start_gc_world", &g_il2.start_gc_world);
    ok &= Sym("il2cpp_runtime_invoke", &g_il2.runtime_invoke);
    ok &= Sym("il2cpp_object_unbox", &g_il2.object_unbox);
    ok &= Sym("il2cpp_runtime_class_init", &g_il2.runtime_class_init);
    return ok;
}

void* FindImage(const char* wanted) {
    void* domain = g_il2.domain_get();
    if (!domain) return nullptr;
    size_t count = 0;
    void** assemblies = g_il2.domain_get_assemblies(domain, &count);
    if (!assemblies) return nullptr;
    for (size_t i = 0; i < count; ++i) {
        void* img = g_il2.assembly_get_image(assemblies[i]);
        if (!img) continue;
        const char* name = g_il2.image_get_name(img);
        if (name && strcmp(name, wanted) == 0) return img;
    }
    return nullptr;
}

void* FindClass(void* image, const char* ns, const char* name) {
    if (!image) return nullptr;
    return g_il2.class_from_name(image, ns, name);
}

void* FindMethod(void* klass, const char* name, int argc) {
    if (!klass) return nullptr;
    return g_il2.class_get_method_from_name(klass, name, argc);
}

// True once libil2cpp.so appears in our own memory map (it is loaded by
// libunity without guaranteeing RTLD_GLOBAL, so probe the map first and
// never dlopen it into a second copy).
bool LibIl2cppMapped() {
    FILE* f = fopen("/proc/self/maps", "re");
    if (!f) return false;
    char line[512];
    bool found = false;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "libil2cpp.so")) {
            found = true;
            break;
        }
    }
    fclose(f);
    return found;
}

} // namespace

double NowMsMono() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

bool RuntimeMetadataReady() {
    static uintptr_t base = 0;
    if (base == 0 && g_il2.domain_get) {
        Dl_info di{};
        if (dladdr(reinterpret_cast<void*>(g_il2.domain_get), &di) != 0 && di.dli_fbase) {
            base = reinterpret_cast<uintptr_t>(di.dli_fbase);
            wwh_log("il2cpp: base=%p", (void*)base);
        }
    }
    if (base == 0) return false;
    // il2cpp_domain_get (this build) does:
    //   adrp x8, 0x9e88000; ldr x8, [x8,#0x128]; ldr x0, [x8,#0x10]
    // until both pointers are non-null, Domain::Get() dereferences null.
    void* reg = *reinterpret_cast<void**>(base + 0x9e88128);
    if (!reg) return false;
    void* meta = *reinterpret_cast<void**>(static_cast<uint8_t*>(reg) + 0x10);
    return meta != nullptr;
}

bool Il2cppInit() {
    if (g_klassNetworkPlayer && g_miTransformGetPos && g_miCameraGetMain) return true;

    if (!g_il2.handle) {
        if (!LibIl2cppMapped()) return false;
        wwh_log("il2cpp: opening handle");
        g_il2.handle = dlopen("libil2cpp.so", RTLD_NOW | RTLD_NOLOAD);
        if (!g_il2.handle) {
            g_il2.handle = dlopen("libil2cpp.so", RTLD_NOW);
        }
        if (!g_il2.handle) {
            LOGE("dlopen libil2cpp failed: %s", dlerror());
            return false;
        }
        if (!ResolveSymbols()) {
            dlclose(g_il2.handle);
            memset(&g_il2, 0, sizeof(g_il2));
            return false;
        }
        wwh_log("il2cpp: symbols resolved");
    }

    if (!RuntimeMetadataReady()) {
        static int readyLog = 0;
        if (readyLog++ % 10 == 0) wwh_log("il2cpp: waiting runtime metadata (poll %d)", readyLog);
        return false;
    }

    void* domain = g_il2.domain_get();
    if (!domain) {
        static int noDom = 0;
        if (noDom++ % 10 == 0) wwh_log("il2cpp: domain null");
        return false;
    }
    wwh_log("il2cpp: domain=%p", domain);
    if (!g_threadAttached && g_il2.thread_attach) {
        g_il2.thread_attach(domain);
        g_threadAttached = true;
        wwh_log("il2cpp: thread attached");
    }
    void* asmImage = FindImage("Assembly-CSharp.dll");
    static int imgLog = 0;
    if (!asmImage && imgLog++ % 10 == 0) wwh_log("il2cpp: Assembly-CSharp image null");
    void* coreImage = FindImage("UnityEngine.CoreModule.dll");
    if (!asmImage || !coreImage) return false;
    if (imgLog++ < 3) wwh_log("il2cpp: images asm=%p core=%p", asmImage, coreImage);

    if (!g_klassNetworkPlayer) {
        wwh_log("il2cpp: resolving classes");
        g_klassNetworkPlayer = FindClass(asmImage, "", "NetworkPlayer");
        g_klassLocalHolder = FindClass(asmImage, "", "abababaababaaaaaaaaababbbbaaaabbbbbbaabaabaaabb");
        g_klassFpc = FindClass(asmImage, "", "FirstPersonController");
        g_klassTransform = FindClass(coreImage, "UnityEngine", "Transform");
        g_klassCamera = FindClass(coreImage, "UnityEngine", "Camera");
        g_klassComponent = FindClass(coreImage, "UnityEngine", "Component");
        g_klassObject = FindClass(coreImage, "UnityEngine", "Object");
        g_klassGameObject = FindClass(coreImage, "UnityEngine", "GameObject");
        // TypeDefIndex 3584: MonoBehaviour that owns a List<NetworkPlayer> at +0x20.
        g_klassPlayerList = FindClass(asmImage, "", "bbbbaaaababbababaaababbaabbaaabbbabaabbbbaabbbb");
        ClassInit(g_klassNetworkPlayer);
        ClassInit(g_klassLocalHolder);
        ClassInit(g_klassFpc);
        ClassInit(g_klassTransform);
        ClassInit(g_klassCamera);
        ClassInit(g_klassComponent);
        ClassInit(g_klassObject);
        if (g_klassPlayerList) ClassInit(g_klassPlayerList);
        wwh_log("il2cpp: class init done");
        wwh_log("il2cpp: classes np=%p holder=%p fpc=%p tr=%p cam=%p comp=%p obj=%p",
                g_klassNetworkPlayer, g_klassLocalHolder, g_klassFpc, g_klassTransform,
                g_klassCamera, g_klassComponent, g_klassObject);
    }
    if (!g_klassNetworkPlayer || !g_klassLocalHolder || !g_klassTransform ||
        !g_klassCamera || !g_klassComponent) {
        static int clsLog = 0;
        if (clsLog++ % 10 == 0) wwh_log("il2cpp: classes missing");
        return false;
    }

    if (!g_miTransformGetPos) {
        g_miTransformGetPos = FindMethod(g_klassTransform, "get_position", 0);
        g_miTransformGetRot = FindMethod(g_klassTransform, "get_rotation", 0);
        g_miTransformSetRot = FindMethod(g_klassTransform, "set_rotation", 1);
        g_miCameraGetMain = FindMethod(g_klassCamera, "get_main", 0);
        g_miCameraGetFov = FindMethod(g_klassCamera, "get_fieldOfView", 0);
        g_miCameraGetAspect = FindMethod(g_klassCamera, "get_aspect", 0);
        g_miComponentGetTransform = FindMethod(g_klassComponent, "get_transform", 0);
        g_miFindObjectsOfType = FindMethod(g_klassObject, "FindObjectsOfType", 1);
        wwh_log("il2cpp: methods pos=%p/%p rot=%p/%p setrot=%p/%p cam=%p/%p fov=%p asp=%p comp=%p",
                g_miTransformGetPos, MethodPtr(g_miTransformGetPos),
                g_miTransformGetRot, MethodPtr(g_miTransformGetRot),
                g_miTransformSetRot, MethodPtr(g_miTransformSetRot),
                g_miCameraGetMain, MethodPtr(g_miCameraGetMain),
                g_miCameraGetFov, g_miCameraGetAspect, g_miComponentGetTransform);
    }
    if (!g_miTransformGetPos || !g_miTransformSetRot || !g_miCameraGetMain) {
        LOGE("method resolve incomplete: pos=%p setrot=%p main=%p",
             (void*)g_miTransformGetPos, (void*)g_miTransformSetRot, (void*)g_miCameraGetMain);
        return false;
    }
    LOGI("il2cpp ready");
    wwh_log("il2cpp: READY");
    return true;
}

void Il2cppAttachThread() {
    if (g_threadAttached) return;
    if (g_il2.thread_attach && g_il2.domain_get) {
        void* domain = g_il2.domain_get();
        if (domain) {
            g_il2.thread_attach(domain);
            g_threadAttached = true;
        }
    }
}

Vec3 TransformGetPos(void* transform) {
    using Fn = Vec3 (*)(void*, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miTransformGetPos));
    Vec3 out{0, 0, 0};
    if (!fn || !transform || GuardDisabled("Transform.get_position")) return out;
    if (GUARD_TRY("Transform.get_position") == 0) {
        out = fn(transform, g_miTransformGetPos);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Transform.get_position");
    return out;
}

Quat TransformGetRot(void* transform) {
    using Fn = Quat (*)(void*, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miTransformGetRot));
    Quat out{0, 0, 0, 1};
    if (!fn || !transform || GuardDisabled("Transform.get_rotation")) return out;
    if (GUARD_TRY("Transform.get_rotation") == 0) {
        out = fn(transform, g_miTransformGetRot);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Transform.get_rotation");
    return out;
}

void TransformSetRot(void* transform, Quat q) {
    using Fn = void (*)(void*, Quat, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miTransformSetRot));
    if (!fn || !transform || GuardDisabled("Transform.set_rotation")) return;
    if (GUARD_TRY("Transform.set_rotation") == 0) {
        fn(transform, q, g_miTransformSetRot);
        GUARD_OK();
        return;
    }
    GUARD_FAIL("Transform.set_rotation");
}

void* CameraGetMain() {
    using Fn = void* (*)(const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miCameraGetMain));
    void* out = nullptr;
    if (!fn || GuardDisabled("Camera.get_main")) return nullptr;
    if (GUARD_TRY("Camera.get_main") == 0) {
        out = fn(g_miCameraGetMain);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Camera.get_main");
    return nullptr;
}

float CameraGetFov(void* camera) {
    using Fn = float (*)(void*, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miCameraGetFov));
    float out = 0.0f;
    if (!fn || !camera || GuardDisabled("Camera.get_fieldOfView")) return out;
    if (GUARD_TRY("Camera.get_fieldOfView") == 0) {
        out = fn(camera, g_miCameraGetFov);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Camera.get_fieldOfView");
    return out;
}

float CameraGetAspect(void* camera) {
    using Fn = float (*)(void*, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miCameraGetAspect));
    float out = 0.0f;
    if (!fn || !camera || GuardDisabled("Camera.get_aspect")) return out;
    if (GUARD_TRY("Camera.get_aspect") == 0) {
        out = fn(camera, g_miCameraGetAspect);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Camera.get_aspect");
    return out;
}

void* ComponentGetTransform(void* component) {
    using Fn = void* (*)(void*, const void*);
    Fn fn = reinterpret_cast<Fn>(MethodPtr(g_miComponentGetTransform));
    void* out = nullptr;
    if (!fn || !component || GuardDisabled("Component.get_transform")) return nullptr;
    if (GUARD_TRY("Component.get_transform") == 0) {
        out = fn(component, g_miComponentGetTransform);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("Component.get_transform");
    return nullptr;
}

void* GetStaticFieldData(void* klass) {
    void* out = nullptr;
    if (!klass || !g_il2.class_get_static_field_data || GuardDisabled("class_get_static_field_data")) {
        return nullptr;
    }
    if (GUARD_TRY("class_get_static_field_data") == 0) {
        out = g_il2.class_get_static_field_data(klass);
        GUARD_OK();
        return out;
    }
    GUARD_FAIL("class_get_static_field_data");
    return nullptr;
}

void* ReadStaticPtr(void* klass, size_t off) {
    void* data = GetStaticFieldData(klass);
    if (!data) return nullptr;
    return *reinterpret_cast<void**>(static_cast<uint8_t*>(data) + off);
}

bool ClassInit(void* klass) {
    if (!klass || !g_il2.runtime_class_init || GuardDisabled("il2cpp_runtime_class_init")) return false;
    int ok = 0;
    if (GUARD_TRY("il2cpp_runtime_class_init") == 0) {
        g_il2.runtime_class_init(klass);
        GUARD_OK();
        return true;
    }
    GUARD_FAIL("il2cpp_runtime_class_init");
    return false;
}



void* FindNetworkPlayersArray() { return nullptr; }

bool SafeClassName(void* klass, char* out, size_t n) {
    if (!klass || !out || n == 0) return false;
    out[0] = '\0';
    if (GUARD_TRY("il2cpp_class_get_name") == 0) {
        const char* name = g_il2.class_get_name ? g_il2.class_get_name(klass) : nullptr;
        if (name) {
            size_t i = 0;
            for (; i + 1 < n && name[i]; ++i) out[i] = name[i];
            out[i] = '\0';
        }
        GUARD_OK();
        return out[0] != '\0';
    }
    GUARD_FAIL("il2cpp_class_get_name");
    return false;
}

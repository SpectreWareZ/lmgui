// il2cpp_api.h — runtime il2cpp symbol resolver for the WWH module.
// Everything is looked up with dlsym against the already-loaded libil2cpp.so;
// no offsets in this file depend on the ELF layout.
#pragma once

#include <stddef.h>
#include <stdint.h>

struct Vec3 {
    float x, y, z;
};

struct Quat {
    float x, y, z, w;
};

struct Il2CppApi {
    void* handle;
    void* (*domain_get)();
    void** (*domain_get_assemblies)(void* domain, size_t* count);
    void* (*assembly_get_image)(void* assembly);
    const char* (*image_get_name)(void* image);
    void* (*class_from_name)(void* image, const char* ns, const char* name);
    void* (*class_get_method_from_name)(void* klass, const char* name, int argc);
    void* (*class_get_field_from_name)(void* klass, const char* name);
    int (*field_get_offset)(void* field);
    void* (*class_get_type)(void* klass);
    void* (*type_get_object)(const void* type);
    void* (*class_get_static_field_data)(void* klass);
    void* (*thread_attach)(void* domain);
    void* (*object_get_class)(void* obj);
    const char* (*class_get_name)(void* klass);
    void (*gc_foreach_heap)(void (*func)(void*, void*), void* user_data);
    void (*stop_gc_world)();
    void (*start_gc_world)();
    void* (*runtime_invoke)(const void* method, void* obj, void** params, void** exc);
    void* (*object_unbox)(void* obj);
    void (*runtime_class_init)(void* klass);
};

extern Il2CppApi g_il2;

// Resolves classes + methods; returns true once the game runtime is ready.
bool Il2cppInit();
void Il2cppAttachThread();

// Resolved game classes (void* == Il2CppClass*).
extern void* g_klassNetworkPlayer;
extern void* g_klassLocalHolder;
extern void* g_klassFpc;
extern void* g_klassTransform;
extern void* g_klassCamera;
extern void* g_klassComponent;
extern void* g_klassGameObject;
extern void* g_klassObject;
extern void* g_klassPlayerList;   // holds List<NetworkPlayer>

// MethodInfo* pointers (the trailing arg managed methods receive).
extern const void* g_miTransformGetPos;
extern const void* g_miTransformGetRot;
extern const void* g_miTransformSetRot;
extern const void* g_miCameraGetMain;
extern const void* g_miCameraGetFov;
extern const void* g_miCameraGetAspect;
extern const void* g_miComponentGetTransform;
extern const void* g_miFindObjectsOfType;

static inline void* MethodPtr(const void* mi) {
    return mi ? *reinterpret_cast<void* const*>(mi) : nullptr;
}

// Direct method-pointer calls. Offsets into MethodInfo were verified against
// il2cpp_runtime_invoke: +0x0 methodPointer, +0x10 invoker, +0x28 return_type.
Vec3 TransformGetPos(void* transform);
Quat TransformGetRot(void* transform);
void TransformSetRot(void* transform, Quat q);
void* CameraGetMain();
float CameraGetFov(void* camera);
float CameraGetAspect(void* camera);
void* ComponentGetTransform(void* component);

// Static-field access with fault recovery + explicit class initialization.
void* GetStaticFieldData(void* klass);
void* ReadStaticPtr(void* klass, size_t off);
bool ClassInit(void* klass);
bool SafeClassName(void* klass, char* out, size_t n);

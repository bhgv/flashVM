/* Copyright (c) 2026 bhgv
 * EN: Load the platform's EGL and GLES entry points without linking a renderer.
 * RU: Подключать функции EGL и GLES платформы без линковки с рендерером.
 */
#include "egl_private.hpp"
#include <cstring>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif


/* EN: Transfer a non-null ABI symbol to the typed slot only at equal pointer size.
 * RU: Передать непустой адрес ABI в типизированное поле только при равных размерах. */
template<typename Function, typename Address>
static bool assign_symbol(Function &slot, Address address)
{
    if (!address || sizeof(address) != sizeof(slot))
    {
        return false;
    }
    std::memcpy(&slot, &address, sizeof(slot));
    return true;
}


/* EN: Resolve a named export of a loaded module. No ownership transfer.
 * RU: Найти экспорт по имени в загруженном модуле без передачи владения. */
template<typename Function>
static bool resolve(Function &slot, void *module, const char *name)
{
#if defined(_WIN32)
    return assign_symbol(slot, GetProcAddress(static_cast<HMODULE>(module), name));
#else
    return assign_symbol(slot, dlsym(module, name));
#endif
}


/* EN/RU: See egl_private.hpp / См. egl_private.hpp. */
bool fvm_egl_load(FvmEgl &owner)
{
#if defined(_WIN32)
    /* EN: Allow app-local ANGLE and the system directory, never search the working directory.
     * RU: ANGLE рядом с приложением или в системной папке, без поиска в рабочей папке. */
    const DWORD search = LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32;
    owner.eglLibrary = LoadLibraryExW(L"libEGL.dll", NULL, search);
    owner.glLibrary = LoadLibraryExW(L"libGLESv2.dll", NULL, search);
#elif defined(__ANDROID__)
    owner.eglLibrary = dlopen("libEGL.so", RTLD_NOW | RTLD_LOCAL);
    owner.glLibrary = dlopen("libGLESv3.so", RTLD_NOW | RTLD_LOCAL);
#else
    /* EN: A display is process-wide. Leave EGL resident when the loader allows
     * it, while continuing to balance every handle returned by dlopen.
     * RU: Дисплей общий. Если загрузчик позволяет, оставить EGL в процессе,
     * по-прежнему закрывая каждый дескриптор, полученный от dlopen. */
    int flags = RTLD_NOW | RTLD_LOCAL;
#ifdef RTLD_NODELETE
    flags |= RTLD_NODELETE;
#endif
    owner.eglLibrary = dlopen("libEGL.so.1", flags);
    owner.glLibrary = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_LOCAL);
#endif
    void *module = owner.eglLibrary;
    FvmEglApi &api = owner.api;
    if (!module || !owner.glLibrary ||
        !resolve(api.getDisplay, module, "eglGetDisplay") ||
        !resolve(api.initialize, module, "eglInitialize") ||
        !resolve(api.chooseConfig, module, "eglChooseConfig") ||
        !resolve(api.createPbufferSurface, module, "eglCreatePbufferSurface") ||
        !resolve(api.destroySurface, module, "eglDestroySurface") ||
        !resolve(api.createContext, module, "eglCreateContext") ||
        !resolve(api.destroyContext, module, "eglDestroyContext") ||
        !resolve(api.bindAPI, module, "eglBindAPI") ||
        !resolve(api.queryAPI, module, "eglQueryAPI") ||
        !resolve(api.getCurrentContext, module, "eglGetCurrentContext") ||
        !resolve(api.getCurrentDisplay, module, "eglGetCurrentDisplay") ||
        !resolve(api.getCurrentSurface, module, "eglGetCurrentSurface") ||
        !resolve(api.makeCurrent, module, "eglMakeCurrent") ||
        !resolve(api.getProcAddress, module, "eglGetProcAddress") ||
        !resolve(api.queryString, module, "eglQueryString"))
    {
        return false;
    }
    assign_symbol(api.getPlatformDisplayEXT, api.getProcAddress("eglGetPlatformDisplayEXT"));
    assign_symbol(api.queryDevicesEXT, api.getProcAddress("eglQueryDevicesEXT"));
    assign_symbol(api.queryDeviceStringEXT, api.getProcAddress("eglQueryDeviceStringEXT"));
    return true;
}


/* EN/RU: See egl_private.hpp / См. egl_private.hpp. */
bool fvm_egl_load_gl(FvmEgl &owner)
{
#define FVM_GL_ENTRY(type, name) \
    if (!resolve(owner.gl.name, owner.glLibrary, #name) && \
        !assign_symbol(owner.gl.name, owner.api.getProcAddress(#name))) \
    { \
        return false; \
    }
#include "gles_entries.inc"
#undef FVM_GL_ENTRY
    return true;
}


/* EN: Drop one owned module reference, including partial initialization.
 * RU: Освободить ссылку на модуль, в том числе при неполной инициализации. */
static void unload(void *module)
{
    if (module)
    {
#if defined(_WIN32)
        FreeLibrary(static_cast<HMODULE>(module));
#else
        dlclose(module);
#endif
    }
}


/* EN/RU: See egl_private.hpp / См. egl_private.hpp. */
void fvm_egl_unload(FvmEgl &owner)
{
    unload(owner.glLibrary);
    unload(owner.eglLibrary);
}

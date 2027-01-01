/* Copyright (c) 2026 bhgv
 * EN: Load the platform's EGL and GLES entry points without linking a renderer.
 * RU: Подключать функции EGL и GLES платформы без линковки с рендерером.
 */
#include "egl_private.hpp"
#include "pack_constants.h"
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
    resolve(api.queryContext, module, "eglQueryContext");
    assign_symbol(api.getPlatformDisplayEXT, api.getProcAddress("eglGetPlatformDisplayEXT"));
    assign_symbol(api.queryDevicesEXT, api.getProcAddress("eglQueryDevicesEXT"));
    assign_symbol(api.queryDeviceStringEXT, api.getProcAddress("eglQueryDeviceStringEXT"));
    return true;
}


/* EN: Resolve one advertised entry point of the current context. Use the
 * platform export when available, otherwise EGL. No library ownership change.
 * RU: Разрешить объявленную функцию текущего контекста через экспорт или EGL.
 * Владение библиотекой не изменяется. */
template<typename Function>
static bool indexed_symbol(FvmEgl &owner, Function &slot, const char *name, const char *suffix)
{
    char full[40];
    if (std::strlen(name) + std::strlen(suffix) >= sizeof(full))
    {
        return false;
    }
    std::strcpy(full, name);
    std::strcat(full, suffix);
    return resolve(slot, owner.glLibrary, full) || assign_symbol(slot, owner.api.getProcAddress(full));
}


/* EN: Probe one complete naming family, never mix extension families.
 * Transfer only a fully resolved dispatch. The current context owns support.
 * RU: Проверить полное семейство имён без смешивания расширений. Передать
 * только полностью разрешённую таблицу. Допуск относится к текущему контексту. */
static bool indexed_family(FvmEgl &owner, const char *suffix)
{
    FvmGlIndexed candidate = FvmGlIndexed();
    if (!indexed_symbol(owner, candidate.enable, "glEnablei", suffix) ||
        !indexed_symbol(owner, candidate.disable, "glDisablei", suffix) ||
        !indexed_symbol(owner, candidate.equation, "glBlendEquationi", suffix) ||
        !indexed_symbol(owner, candidate.blend, "glBlendFunci", suffix) ||
        !indexed_symbol(owner, candidate.mask, "glColorMaski", suffix))
    {
        return false;
    }
    owner.gl.indexed = candidate;
    return true;
}


/* EN: Query the live context version and exact extension tokens after the
 * mandatory table is ready. Missing optional support leaves GLES 3.0 usable.
 * RU: Проверить версию живого контекста и точные имена расширений после
 * основной таблицы. Без необязательной функции GLES 3.0 остаётся доступным. */
static void load_indexed(FvmEgl &owner)
{
    owner.gl.indexed = FvmGlIndexed();
    GLint major = 0;
    GLint minor = 0;
    GLint count = 0;
    owner.gl.glGetIntegerv(GL_MAJOR_VERSION, &major);
    owner.gl.glGetIntegerv(GL_MINOR_VERSION, &minor);
    owner.gl.glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    if (owner.gl.glGetError() != GL_NO_ERROR)
    {
        return;
    }
    if ((major > 3 || (major == 3 && minor >= 2)) && indexed_family(owner, ""))
    {
        return;
    }
    bool oes = false;
    bool ext = false;
    for (GLint i = 0; i < count; ++i)
    {
        const GLubyte *bytes = owner.gl.glGetStringi(GL_EXTENSIONS, i);
        const char *name = reinterpret_cast<const char *>(bytes);
        if (name)
        {
            oes = oes || !std::strcmp(name, "GL_OES_draw_buffers_indexed");
            ext = ext || !std::strcmp(name, "GL_EXT_draw_buffers_indexed");
        }
    }
    if (owner.gl.glGetError() != GL_NO_ERROR || (oes && indexed_family(owner, "OES")))
    {
        return;
    }
    if (ext)
    {
        indexed_family(owner, "EXT");
    }
}


/* EN: Inspect this current context's exact extension names once. owner owns
 * the dispatch table. Zero means RGB rows need portable CPU reordering.
 * RU: Однократно проверить имена расширений текущего контекста owner.
 * Ноль означает переносимую перестановку строк на CPU. */
static void load_reverse_pack(FvmEgl &owner)
{
    owner.gl.reverse_pack = 0;
    GLint count = 0;
    owner.gl.glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    if (owner.gl.glGetError() != GL_NO_ERROR)
    {
        return;
    }
    GLenum token = 0;
    for (GLint i = 0; i < count; ++i)
    {
        const char *name = reinterpret_cast<const char *>(owner.gl.glGetStringi(GL_EXTENSIONS, i));
        if (name && !std::strcmp(name, "GL_ANGLE_pack_reverse_row_order"))
        {
            token = FVM_GLES_PACK_REVERSE_ANGLE;
        }
        else if (name && !std::strcmp(name, "GL_MESA_pack_invert") && !token)
        {
            token = FVM_GLES_PACK_INVERT_MESA;
        }
    }
    if (owner.gl.glGetError() == GL_NO_ERROR)
    {
        owner.gl.reverse_pack = token;
    }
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
    if (owner.peer != EGL_NO_CONTEXT &&
        (!indexed_symbol(owner, owner.fence, "glFenceSync", "") ||
         !indexed_symbol(owner, owner.wait, "glWaitSync", "") ||
         !indexed_symbol(owner, owner.releaseSync, "glDeleteSync", "") ||
         !indexed_symbol(owner, owner.flush, "glFlush", "")))
    {
        return false;
    }
    owner.gl.invalidate = 0;
    indexed_symbol(owner,owner.gl.invalidate,"glInvalidateFramebuffer","");
    load_indexed(owner);
    load_reverse_pack(owner);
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

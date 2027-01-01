/* Copyright (c) 2026 bhgv
 * EN: Probe, attach and detach a private pbuffer without taking over the host display.
 * RU: Проверить и переключать отдельную поверхность без захвата дисплея хоста.
 */
#include "egl_private.hpp"
#include "egl_shared.hpp"
#include <cstdlib>
#include <cstring>
#include <new>

static const char display_unavailable[] = "EGL display unavailable"; /* Least specific error / Общая ошибка. */


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
bool fvm_egl_enter(FvmEgl *owner)
{
    if (!owner || owner->entered)
    {
        return false;
    }
    const FvmEglApi &api = owner->api;
    owner->previousApi = api.queryAPI();
    if (owner->previousApi == EGL_NONE || !api.bindAPI(EGL_OPENGL_ES_API))
    {
        return false;
    }
    /* EN: Save the GL binding even if the host had selected another client API.
     * RU: Сохранить привязку GL, даже если хост выбрал другой клиентский API. */
    owner->previousDisplay = api.getCurrentDisplay();
    owner->previousContext = api.getCurrentContext();
    owner->previousRead = api.getCurrentSurface(EGL_READ);
    owner->previousDraw = api.getCurrentSurface(EGL_DRAW);
    if (!api.makeCurrent(owner->display, owner->surface, owner->surface, owner->context))
    {
        api.bindAPI(owner->previousApi);
        return false;
    }
    owner->entered = true;
    return true;
}


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
void fvm_egl_leave(FvmEgl *owner)
{
    if (owner && owner->entered)
    {
        const FvmEglApi &api = owner->api;
        if (owner->previousContext == EGL_NO_CONTEXT ||
            !api.makeCurrent(owner->previousDisplay, owner->previousDraw,
                             owner->previousRead, owner->previousContext))
        {
            api.makeCurrent(owner->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
        api.bindAPI(owner->previousApi);
        owner->entered = false;
    }
}


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
void fvm_egl_close(FvmEgl *owner)
{
    if (!owner)
    {
        return;
    }
    fvm_egl_leave(owner);
    if (owner->context != EGL_NO_CONTEXT)
    {
        owner->api.destroyContext(owner->display, owner->context);
    }
    if (owner->surface != EGL_NO_SURFACE)
    {
        owner->api.destroySurface(owner->display, owner->surface);
    }
    /* EN: eglInitialize is not reference counted. Terminating this shared display
     * could invalidate another Stage3D plane, a window or a different VM.
     * RU: eglInitialize не считает ссылки. Закрытие общего дисплея может сломать
     * другую плоскость Stage3D, окно хоста или другую ВМ. */
    fvm_egl_unload(*owner);
    delete owner;
}


/* EN: Ask the loaded driver for an explicit adapter, otherwise a native display
 * or Mesa's window-system-independent display as requested.
 * RU: Запросить у драйвера явный адаптер, иначе дисплей системы или дисплей
 * Mesa без оконного сервера в зависимости от запроса. */
static EGLDisplay select_display(const FvmEglApi &api, bool surfaceless, EGLDeviceEXT device)
{
    if (device != EGL_NO_DEVICE_EXT)
    {
        return api.getPlatformDisplayEXT ?
            api.getPlatformDisplayEXT(EGL_PLATFORM_DEVICE_EXT, device, NULL) : EGL_NO_DISPLAY;
    }
    if (!surfaceless)
    {
        return api.getDisplay(EGL_DEFAULT_DISPLAY);
    }
    const char *extensions = api.queryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
    if (!api.getPlatformDisplayEXT || !extensions ||
        !std::strstr(extensions, "EGL_MESA_platform_surfaceless"))
    {
        return EGL_NO_DISPLAY;
    }
    return api.getPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
}


/* EN: Create one pbuffer/context pair, restoring the host API before returning.
 * On error, partial resources remain attached to owner for the caller to close.
 * RU: Создать пару поверхность/контекст и восстановить API хоста. При ошибке
 * созданные ресурсы остаются у owner для последующего закрытия. */
static const char *create_context(FvmEgl &owner, bool surfaceless, EGLDeviceEXT device, bool allowSoftware)
{
    const EGLint request[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, FVM_EGL_BYTE_BITS,
        EGL_GREEN_SIZE, FVM_EGL_BYTE_BITS,
        EGL_BLUE_SIZE, FVM_EGL_BYTE_BITS,
        EGL_ALPHA_SIZE, FVM_EGL_BYTE_BITS,
        EGL_NONE
    };
    const EGLint extent[] = {
        EGL_WIDTH, FVM_EGL_PROBE_EDGE,
        EGL_HEIGHT, FVM_EGL_PROBE_EDGE,
        EGL_NONE
    };
    const EGLint version[] = { EGL_CONTEXT_CLIENT_VERSION, FVM_EGL_ES_MAJOR, EGL_NONE };
    FvmEglApi &api = owner.api;
    if (owner.peer == EGL_NO_CONTEXT)
    {
        owner.display = select_display(api, surfaceless, device);
        if (owner.display == EGL_NO_DISPLAY || !api.initialize(owner.display, NULL, NULL))
        {
            return display_unavailable;
        }
    }
    EGLConfig config = NULL;
    EGLint count = 0;
    if (!api.chooseConfig(owner.display, request, &config, 1, &count) || !count)
    {
        return "No EGL ES3 pbuffer configuration";
    }
    owner.surface = api.createPbufferSurface(owner.display, config, extent);
    if (owner.surface == EGL_NO_SURFACE)
    {
        return "EGL pbuffer creation failed";
    }
    const EGLenum previous = api.queryAPI();
    if (previous == EGL_NONE || !api.bindAPI(EGL_OPENGL_ES_API))
    {
        return "Cannot bind EGL ES API";
    }
    owner.context = api.createContext(owner.display, config, owner.peer, version);
    api.bindAPI(previous);
    if (owner.context == EGL_NO_CONTEXT || !fvm_egl_enter(&owner))
    {
        return "EGL ES3 context unavailable";
    }
    const char *error = "Missing GLES3 functions";
    if (fvm_egl_load_gl(owner))
    {
        /* EN: A shared producer never reads pixels, including during creation.
         * RU: Общий производитель не читает пиксели даже при создании. */
        error = owner.peer == EGL_NO_CONTEXT ? fvm_egl_probe(owner, allowSoftware) : fvm_egl_identify(owner);
    }
    fvm_egl_leave(&owner);
    return error;
}


/* EN/RU: See egl_shared.hpp / См. egl_shared.hpp. */
FvmEgl *fvm_egl_open_shared()
{
    FvmEgl *owner = new (std::nothrow) FvmEgl();
    if (!owner)
    {
        return NULL;
    }
    if (fvm_egl_load(*owner) && owner->api.queryContext && owner->api.queryAPI() == EGL_OPENGL_ES_API)
    {
        owner->display = owner->api.getCurrentDisplay();
        owner->peer = owner->api.getCurrentContext();
        EGLint version = 0;
        EGLint type = 0;
        if (owner->display != EGL_NO_DISPLAY && owner->peer != EGL_NO_CONTEXT &&
            owner->api.queryContext(owner->display, owner->peer, EGL_CONTEXT_CLIENT_TYPE, &type) &&
            type == EGL_OPENGL_ES_API &&
            owner->api.queryContext(owner->display, owner->peer, EGL_CONTEXT_CLIENT_VERSION, &version) &&
            version >= FVM_EGL_ES_MAJOR && !create_context(*owner, false, EGL_NO_DEVICE_EXT, true) &&
            fvm_egl_host_current(owner))
        {
            return owner;
        }
    }
    fvm_egl_close(owner);
    return NULL;
}


/* EN: Attempt one display type. Preserve the error if it is more specific than
 * the alternate display being absent. Transfer a detached owner on success.
 * RU: Проверить один тип дисплея. Сохранить точную причину ошибки, если другой
 * дисплей отсутствует. При успехе передать отвязанный контекст. */
static FvmEgl *attempt(bool surfaceless, const char *&reason, bool allowSoftware,
    EGLDeviceEXT device = EGL_NO_DEVICE_EXT)
{
    FvmEgl *owner = new (std::nothrow) FvmEgl();
    if (!owner)
    {
        reason = "EGL owner allocation failed";
        return NULL;
    }
    const char *error = fvm_egl_load(*owner) ?
        create_context(*owner, surfaceless, device, allowSoftware) : "EGL/GLES libraries unavailable";
    if (!error)
    {
        return owner;
    }
    if (!reason || error != display_unavailable)
    {
        reason = error;
    }
    fvm_egl_close(owner);
    return NULL;
}


#if defined(__linux__) && !defined(__ANDROID__)
/* EN: Probe adapters outside the default window system such as a headless GPU.
 * The enumeration library must stay loaded while the borrowed device IDs are used.
 * Return the first GPU that also passes the draw test. Keep earlier diagnostics.
 * RU: Проверить адаптеры вне основной оконной системы, например GPU без монитора.
 * Библиотека остаётся загруженной, пока нужны заимствованные идентификаторы.
 * Вернуть первый GPU, прошедший проверку рисованием. Сохранить прежнюю диагностику. */
static FvmEgl *find_adapter(const FvmEglApi &api)
{
    if (!api.getPlatformDisplayEXT || !api.queryDevicesEXT || !api.queryDeviceStringEXT)
    {
        return NULL;
    }
    const char *extensions = api.queryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
    EGLint count = 0;
    if (!extensions || !std::strstr(extensions, "EGL_EXT_platform_device") ||
        !std::strstr(extensions, "EGL_EXT_device_base") ||
        !api.queryDevicesEXT(0, NULL, &count) || count <= 0 ||
        static_cast<size_t>(count) > static_cast<size_t>(-1) / sizeof(EGLDeviceEXT))
    {
        return NULL;
    }
    EGLDeviceEXT *devices = new (std::nothrow) EGLDeviceEXT[count];
    if (!devices)
    {
        return NULL;
    }
    EGLint written = 0;
    FvmEgl *selected = NULL;
    if (api.queryDevicesEXT(count, devices, &written))
    {
        for (EGLint i = 0; i < written && i < count; ++i)
        {
            const char *flags = api.queryDeviceStringEXT(devices[i], EGL_EXTENSIONS);
            if (flags && std::strstr(flags, "EGL_MESA_device_software"))
            {
                continue;
            }
            const char *error = NULL;
            FvmEgl *candidate = attempt(false, error, false, devices[i]);
            if (candidate && !candidate->software)
            {
                selected = candidate;
                break;
            }
            fvm_egl_close(candidate);
        }
    }
    delete[] devices;
    return selected;
}
#endif


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
FvmEgl *fvm_egl_open(char *reason, size_t capacity, bool allowSoftware)
{
    const char *failure = NULL;
#if defined(__linux__) && !defined(__ANDROID__)
    const bool headless = !std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY") &&
        !std::getenv("EGL_PLATFORM");
    FvmEgl *owner = attempt(headless, failure, allowSoftware);
    if (!owner || owner->software)
    {
        FvmEgl *alternate = attempt(!headless, failure, allowSoftware);
        if (alternate && (!owner || !alternate->software))
        {
            fvm_egl_close(owner);
            owner = alternate;
        }
        else
        {
            fvm_egl_close(alternate);
        }
    }
    if (!owner || owner->software)
    {
        FvmEgl loader = FvmEgl();
        FvmEgl *adapter = NULL;
        if (owner)
        {
            adapter = find_adapter(owner->api);
        }
        else if (fvm_egl_load(loader))
        {
            adapter = find_adapter(loader.api);
        }
        fvm_egl_unload(loader);
        if (adapter)
        {
            fvm_egl_close(owner);
            owner = adapter;
        }
    }
#else
    FvmEgl *owner = attempt(false, failure, allowSoftware);
#endif
    if (reason && capacity)
    {
        const char *message = owner ? "" : failure;
        size_t length = std::strlen(message);
        if (length >= capacity)
        {
            length = capacity - 1;
        }
        std::memcpy(reason, message, length);
        reason[length] = 0;
    }
    return owner;
}


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
const char *fvm_egl_renderer(FvmEgl *owner)
{
    return owner ? owner->renderer : "";
}


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
bool fvm_egl_software(FvmEgl *owner)
{
    return !owner || owner->software;
}


/* EN/RU: See egl_runtime.hpp / См. egl_runtime.hpp. */
const FvmGl *fvm_egl_gl(FvmEgl *owner)
{
    return owner ? &owner->gl : NULL;
}

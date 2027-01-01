/* Copyright (c) 2026 bhgv
 * EN: Device-local loader, context and saved-thread state. No global current owner.
 * RU: Загрузчик, контекст и состояние потока одного устройства без общего владельца.
 */
#ifndef FVM_PORTS_GLES_EGL_PRIVATE_HPP
#define FVM_PORTS_GLES_EGL_PRIVATE_HPP
#include "egl_runtime.hpp"
#define EGL_NO_PLATFORM_SPECIFIC_TYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>

#define FVM_EGL_RENDERER_BYTES 256 /* Diagnostic prefix including NUL / Имя с нулём. */
#define FVM_EGL_ES_MAJOR 3         /* Minimum shader ABI / Минимальная версия GLES. */
#define FVM_EGL_PROBE_EDGE 1       /* Pbuffer edge in pixels / Сторона в пикселях. */
#define FVM_EGL_BYTE_BITS 8        /* RGBA8 channel width / Разрядность канала. */


/* EN: Per-module EGL functions, including an optional surfaceless display lookup.
 * RU: Функции одной библиотеки EGL с необязательным поиском безоконного дисплея. */
struct FvmEglApi
{
    PFNEGLGETDISPLAYPROC getDisplay;                       /* Native display / Дисплей ОС. */
    PFNEGLINITIALIZEPROC initialize;                       /* Shared driver / Общий драйвер. */
    PFNEGLCHOOSECONFIGPROC chooseConfig;                   /* Pixel format / Формат. */
    PFNEGLCREATEPBUFFERSURFACEPROC createPbufferSurface;    /* Hidden surface / Без окна. */
    PFNEGLDESTROYSURFACEPROC destroySurface;               /* Surface release / Удалить. */
    PFNEGLCREATECONTEXTPROC createContext;                 /* Isolated GL state / Контекст. */
    PFNEGLDESTROYCONTEXTPROC destroyContext;               /* Context release / Удалить. */
    PFNEGLBINDAPIPROC bindAPI;                             /* Thread API / API потока. */
    PFNEGLQUERYCONTEXTPROC queryContext;                 /* Host ES version / Версия ES хоста. */
    PFNEGLQUERYAPIPROC queryAPI;                           /* Previous API / Прежний API. */
    PFNEGLGETCURRENTCONTEXTPROC getCurrentContext;         /* Host GL / Контекст хоста. */
    PFNEGLGETCURRENTDISPLAYPROC getCurrentDisplay;         /* Host display / Дисплей хоста. */
    PFNEGLGETCURRENTSURFACEPROC getCurrentSurface;         /* Host read/draw / Чтение и вывод. */
    PFNEGLMAKECURRENTPROC makeCurrent;                     /* Save/restore / Привязка. */
    PFNEGLGETPROCADDRESSPROC getProcAddress;               /* Extensions / Расширения. */
    PFNEGLQUERYSTRINGPROC queryString;                     /* Capabilities / Возможности. */
    PFNEGLGETPLATFORMDISPLAYEXTPROC getPlatformDisplayEXT; /* Optional / Необязательно. */
    PFNEGLQUERYDEVICESEXTPROC queryDevicesEXT;             /* Device list / Список устройств. */
    PFNEGLQUERYDEVICESTRINGEXTPROC queryDeviceStringEXT;   /* Device flags / Свойства устройства. */
};


/* EN: The caller serializes access. No GL name escapes to the ActionScript layer.
 * RU: Вызывающий исключает параллельный доступ. Имена GL не передаются в ActionScript. */
struct FvmEgl
{
    void *eglLibrary;                       /* Owned EGL reference / Ссылка EGL. */
    void *glLibrary;                        /* Owned ES reference / Ссылка GLES. */
    FvmEglApi api;                          /* EGL procedure table / Функции EGL. */
    FvmGl gl;                               /* GLES procedure table / Функции GLES. */
    EGLDisplay display;                     /* Shared with process / Общий для процесса. */
    EGLSurface surface;                     /* Private pbuffer / Своя поверхность. */
    EGLContext context;                     /* Private ES 3 / Свой контекст ES 3. */
    EGLenum previousApi;                    /* Bound API on entry / Прежний API. */
    EGLDisplay previousDisplay;             /* Borrowed host display / Дисплей хоста. */
    EGLSurface previousRead;                /* Previous read binding / Чтение хоста. */
    EGLSurface previousDraw;                /* Previous draw binding / Вывод хоста. */
    EGLContext peer;                        /* Borrowed host or null / Хост либо null. */
    PFNGLFENCESYNCPROC fence;               /* Issue cross-context fence / Барьер. */
    PFNGLWAITSYNCPROC wait;                 /* Server-side wait / Ожидание на GPU. */
    PFNGLDELETESYNCPROC releaseSync;         /* Retire sync object / Удалить барьер. */
    PFNGLFLUSHPROC flush;                   /* Submit queued work / Отправить работу. */
    EGLContext previousContext;             /* Borrowed host context / Контекст хоста. */
    bool entered;                           /* Must leave / Нужно восстановить привязку. */
    bool software;                          /* Known software driver / Программный драйвер. */
    char renderer[FVM_EGL_RENDERER_BYTES];  /* Diagnostic prefix / Имя драйвера. */
};


/* EN: Resolve EGL and open the GLES library on a fresh owner. Unload also on failure.
 * RU: Загрузить EGL и библиотеку GLES в новый owner. Выгрузка нужна и при ошибке. */
bool fvm_egl_load(FvmEgl &owner);


/* EN: Fill the GLES table with owner's context current. False on any missing function.
 * RU: Заполнить таблицу с текущим контекстом owner. False при пропуске функции. */
bool fvm_egl_load_gl(FvmEgl &owner);


/* EN: Drop owner's library references after destroying all GL/EGL resources.
 * RU: Освободить ссылки owner на библиотеки после удаления объектов GL и EGL. */
void fvm_egl_unload(FvmEgl &owner);


/* EN: Identify the current driver without drawing or reading back. Return NULL or a static error.
 * RU: Определить драйвер без отрисовки и чтения. Вернуть NULL или статическую ошибку. */
const char *fvm_egl_identify(FvmEgl &owner);


/* EN: Verify a real draw on the current owner unless a software driver
 * will be rejected by policy. Return NULL or a static error.
 * RU: Проверить отрисовку текущего owner, кроме программных драйверов,
 * исключённых параметром allowSoftware. Вернуть NULL или строку ошибки. */
const char *fvm_egl_probe(FvmEgl &owner, bool allowSoftware);

#endif

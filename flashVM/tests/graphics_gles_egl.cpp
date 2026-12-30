/* Copyright (c) 2026 bhgv
 * EN: Verify that independent EGL probes and draws preserve another owner's
 * context, surface pixels and GL state. Also exercise driver absence.
 * RU: Убедиться, что проверка EGL и рисование сохраняют чужой контекст,
 * пиксели поверхности и состояние GL. Проверить работу без драйвера.
 */
#include "../ports/gles/egl_runtime.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define FVM_EGL_TEST_SKIP 77        /* No suitable driver / Нет нужного драйвера. */
#define FVM_EGL_TEST_MESSAGE 128    /* Diagnostic bytes / Байты диагностики. */
#define FVM_EGL_TEST_REOPEN 3       /* Independent lifetimes / Повторные открытия. */
#define FVM_EGL_TEST_VIEWPORT 4     /* x, y, width, height / x, y, ширина, высота. */
#define FVM_EGL_TEST_CHANNELS 4     /* One RGBA pixel / Пиксель RGBA. */
#define FVM_EGL_TEST_FULL 255       /* Unit channel / Полная яркость канала. */


namespace
{
/* EN: Distinct viewports make the current context observable without private handles.
 * RU: Разные окна вывода позволяют определить контекст без закрытых дескрипторов. */
const GLint host_view[FVM_EGL_TEST_VIEWPORT] = {2, 3, 5, 7};
const GLint guest_view[FVM_EGL_TEST_VIEWPORT] = {1, 4, 6, 8};
const GLubyte red[FVM_EGL_TEST_CHANNELS] = {FVM_EGL_TEST_FULL, 0, 0, FVM_EGL_TEST_FULL};
const GLubyte blue[FVM_EGL_TEST_CHANNELS] = {0, 0, FVM_EGL_TEST_FULL, FVM_EGL_TEST_FULL};


/* EN: Run the driver policy even on a CI worker without EGL. Mixed-case names
 * and layered renderers must preserve the identity of the underlying device.
 * RU: Проверить распознавание драйвера даже на машине без EGL. Составные
 * имена и смешанный регистр не должны скрывать базовое устройство. */
bool driver_labels()
{
    static const char *const software[] = {
        "Mesa/X.org LLVMPIPE (LLVM 19, 256 bits)",
        "SoFtPiPe",
        "Android Emulator OpenGL ES Translator (Google SwiftShader)",
        "ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero)), Vulkan)",
        "ANGLE (Microsoft, Microsoft Basic Render Driver Direct3D11, D3D11)",
        "D3D12 (Microsoft Basic Render Adapter)",
        "WARP",
        "ANGLE (Microsoft, D3D11 WaRp)",
        "Microsoft WARP12",
        "SWR",
        "Android PixelFlinger 1.4",
        "zink (lavapipe)",
        "GDI Generic"
    };
    static const char *const hardware[] = {
        "Android Emulator OpenGL ES Translator (NVIDIA GeForce RTX 3080)",
        "ANGLE (Qualcomm, Adreno (TM) 740, Vulkan)",
        "Mali-G78",
        "Mesa Intel(R) UHD Graphics",
        "Mesa AMD Radeon Graphics (LLVM 18.1.1)",
        "Timewarp Graphics"
    };
    for (size_t i = 0; i < sizeof(software) / sizeof(software[0]); ++i)
    {
        if (!fvm_egl_software_driver(software[i], NULL))
        {
            std::fprintf(stderr, "Missed software driver: %s\n", software[i]);
            return false;
        }
    }
    for (size_t i = 0; i < sizeof(hardware) / sizeof(hardware[0]); ++i)
    {
        if (fvm_egl_software_driver(hardware[i], "EGL_EXT_device_drm_render_node"))
        {
            std::fprintf(stderr, "Unexpected software classification: %s\n", hardware[i]);
            return false;
        }
    }
    return fvm_egl_software_driver("unidentified", "EGL_MESA_device_software") &&
        fvm_egl_software_driver("unidentified", "EGL_EXT_device_drm EGL_MESA_device_software other") &&
        !fvm_egl_software_driver("unidentified", "EGL_MESA_device_software_test") &&
        !fvm_egl_software_driver("unidentified", "X_EGL_MESA_device_software");
}


/* EN: Verify the bound context's viewport and its default pbuffer's first pixel.
 * RU: Проверить окно вывода текущего контекста и первый пиксель его pbuffer. */
bool matches(const FvmGl &gl, const GLint *view, const GLubyte *color)
{
    GLint actual[FVM_EGL_TEST_VIEWPORT] = {0};
    GLubyte pixel[FVM_EGL_TEST_CHANNELS] = {0};
    gl.glGetIntegerv(GL_VIEWPORT, actual);
    gl.glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    return gl.glGetError() == GL_NO_ERROR && !std::memcmp(actual, view, sizeof(actual)) &&
        !std::memcmp(pixel, color, sizeof(pixel));
}


/* EN: Set a context marker and clear its current draw surface, independent of viewport.
 * RU: Пометить контекст и очистить поверхность рисования независимо от окна вывода. */
bool paint(const FvmGl &gl, const GLint *view, const GLubyte *color)
{
    gl.glViewport(view[0], view[1], view[2], view[3]);
    gl.glClearColor(color[0] ? 1.0f : 0.0f, 0.0f, color[2] ? 1.0f : 0.0f, 1.0f);
    gl.glClear(GL_COLOR_BUFFER_BIT);
    return matches(gl, view, color);
}


/* EN: Check common software labels even in the default run. An explicitly
 * software-only run also covers driver names unknown to this test.
 * RU: Проверить типичные программные драйверы и в обычном режиме. В режиме
 * только программного ES дополнительно проверять незнакомые тесту названия. */
bool classified(FvmEgl *owner, bool software_only)
{
    const char *name = fvm_egl_renderer(owner);
    const bool software = fvm_egl_software(owner);
    const bool known = std::strstr(name, "llvmpipe") || std::strstr(name, "softpipe") ||
        std::strstr(name, "SwiftShader") || std::strstr(name, "Basic Render Driver");
    std::printf("GLES renderer %s, software=%d\n", name, software ? 1 : 0);
    return *name && (software || (!known && !software_only));
}


/* EN: Open, bind, release, rebind and close a second device over an active host.
 * Verify restoration at each handoff and persistence of both owners' surfaces.
 * RU: Открыть, привязать, отпустить, повторно привязать и закрыть второе
 * устройство при активном хосте. Сверить состояние и пиксели обоих владельцев. */
bool nested(const FvmGl &host, bool software_only)
{
    char message[FVM_EGL_TEST_MESSAGE] = {0};
    FvmEgl *owner = fvm_egl_open(message, sizeof(message));
    if (!owner)
    {
        std::fprintf(stderr, "Nested probe failed: %s\n", message);
        return false;
    }
    const FvmGl *guest = fvm_egl_gl(owner);
    bool ok = !message[0] && guest && classified(owner, software_only) &&
        matches(host, host_view, red) && fvm_egl_enter(owner);
    if (ok)
    {
        ok = paint(*guest, guest_view, blue) && !fvm_egl_enter(owner) &&
            matches(*guest, guest_view, blue);
        fvm_egl_leave(owner);
    }
    if (ok)
    {
        ok = matches(host, host_view, red) && fvm_egl_enter(owner) &&
            matches(*guest, guest_view, blue);
        fvm_egl_leave(owner);
    }
    fvm_egl_close(owner);
    return ok && matches(host, host_view, red);
}


/* EN: Exercise multiple independent owners using only the loader's public contract.
 * Return the CTest skip code when a real driver cannot be created at all.
 * RU: Проверить несколько владельцев только через интерфейс загрузчика.
 * Вернуть пропуск CTest, если первый контекст драйвера создать невозможно. */
int lifetimes(bool software_only)
{
    char message[FVM_EGL_TEST_MESSAGE] = {0};
    for (unsigned int i = 0; i < FVM_EGL_TEST_REOPEN; ++i)
    {
        FvmEgl *owner = fvm_egl_open(message, sizeof(message));
        if (!owner)
        {
            std::fprintf(stderr, "GLES unavailable: %s\n", message);
            return i == 0 && message[0] ? FVM_EGL_TEST_SKIP : EXIT_FAILURE;
        }
        const FvmGl *host = fvm_egl_gl(owner);
        bool ok = !message[0] && host && classified(owner, software_only) && fvm_egl_enter(owner);
        if (ok)
        {
            ok = paint(*host, host_view, red) && nested(*host, software_only) &&
                paint(*host, host_view, blue);
            fvm_egl_leave(owner);
        }
        fvm_egl_close(owner);
        if (!ok)
        {
            std::fprintf(stderr, "GLES state mismatch at lifetime %u\n", i);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}


/* EN: Run in a separate process with the EGL vendor list disabled by the test
 * environment. Check diagnostics, truncation and safe null-owner handling.
 * RU: Выполнить в отдельном процессе с отключёнными поставщиками EGL.
 * Проверить диагностику, усечение и обработку пустого владельца. */
int absent()
{
    char message[FVM_EGL_TEST_MESSAGE] = {0};
    FvmEgl *owner = fvm_egl_open(message, sizeof(message));
    if (owner)
    {
        std::fprintf(stderr, "EGL vendor still available: %s\n", fvm_egl_renderer(owner));
        fvm_egl_close(owner);
        return EXIT_FAILURE;
    }
    std::printf("Expected EGL failure: %s\n", message);
    char sentinel[2] = {'x', 'y'};
    owner = fvm_egl_open(sentinel, 1);
    const bool ok = !owner && message[0] && sentinel[0] == 0 && sentinel[1] == 'y' &&
        !fvm_egl_enter(owner) && !fvm_egl_gl(owner) && !*fvm_egl_renderer(owner) &&
        fvm_egl_software(owner);
    fvm_egl_leave(owner);
    fvm_egl_close(owner);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
}


/* EN: No option probes the platform. --software requires a software renderer.
 * --absent requires that no driver is available in this process.
 * RU: Без опций проверяется платформа. --software требует программный рендерер,
 * --absent требует недоступности драйвера в этом процессе. */
int main(int argc, char **argv)
{
    if (!driver_labels())
    {
        std::fprintf(stderr, "GLES device classification failed\n");
        return EXIT_FAILURE;
    }
    if (argc == 1)
    {
        return lifetimes(false);
    }
    if (argc == 2 && !std::strcmp(argv[1], "--software"))
    {
        return lifetimes(true);
    }
    if (argc == 2 && !std::strcmp(argv[1], "--absent"))
    {
        return absent();
    }
    return EXIT_FAILURE;
}

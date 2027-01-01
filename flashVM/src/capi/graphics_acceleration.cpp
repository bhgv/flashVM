/* Copyright (c) 2026 bhgv
 * EN: Select an optional verified EGL driver per device generation. Both paths
 * commit into the same bounded reference surfaces for seamless CPU fallback.
 * RU: Выбор проверенного EGL-драйвера для поколения устройства. Оба пути
 * публикуют результат в общих ограниченных поверхностях для возврата к CPU.
 */
#include "graphics_acceleration.h"
#include <cstring>
#include "preview_mesh.hpp"
#include <climits>
#ifdef FVM_STAGE3D_GLES
#include "gles/batch.hpp"
#include <new>
#endif


/* EN: Terminate one ASCII diagnostic in a fixed-size field, including truncation.
 * RU: Скопировать строку диагностики в фиксированное поле с завершающим нулём. */
static void describe(char *field, const char *text)
{
    size_t size = std::strlen(text);
    if (size >= FVM_STAGE3D_LABEL_SIZE)
    {
        size = FVM_STAGE3D_LABEL_SIZE - 1U;
    }
    std::memset(field, 0, FVM_STAGE3D_LABEL_SIZE);
    std::memcpy(field, text, size);
    field[size] = 0;
}


/* EN/RU: Contract/Договор — graphics_acceleration.h. */
extern "C" void fvm_graphics_accelerate(FVM_GraphicsDevice *device, int policy)
{
    FVM_Stage3DRendererInfo &info = device->renderer;
    fvm_graphics_accelerator_drop(device);
    std::memset(info.renderer, 0, sizeof(info.renderer));
    std::memset(info.status, 0, sizeof(info.status));
    info.struct_size = sizeof(info);
    info.policy = policy;
    if (policy == FVM_STAGE3D_CPU)
    {
        describe(info.status, "CPU requested");
        return;
    }
#ifdef FVM_STAGE3D_GLES
    const bool allowSoftware = policy == FVM_STAGE3D_ALLOW_SOFTWARE_GL;
    FvmEgl *owner = fvm_egl_open(info.status, sizeof(info.status), allowSoftware);
    if (!owner)
    {
        return;
    }
    describe(info.renderer, fvm_egl_renderer(owner));
    const bool software = fvm_egl_software(owner);
    if (software && !allowSoftware)
    {
        describe(info.status, "Software GL detected, using FlashVM CPU");
        fvm_egl_close(owner);
        return;
    }
    FvmAccelerator *engine = new (std::nothrow) FvmAccelerator();
    if (!engine)
    {
        describe(info.status, "No storage for GL state");
        fvm_egl_close(owner);
        return;
    }
    engine->owner = owner;
    device->accelerator = engine;
    info.gles = 1;
    info.hardware = !software;
    describe(info.status, software ? "Software GLES diagnostic" : "Verified GLES 3");
#else
    describe(info.status, "EGL support disabled at build time");
#endif
}


/* EN/RU: Contract/Договор — graphics_acceleration.h. */
extern "C" void fvm_graphics_accelerator_drop(FVM_GraphicsDevice *device)
{
#ifdef FVM_STAGE3D_GLES
    FvmAccelerator *engine = device->accelerator;
    if (engine)
    {
        FvmEgl *owner = engine->owner;
        const bool current = fvm_egl_enter(owner);
        fvm_gles_release_cache(current ? fvm_egl_gl(owner) : 0, &engine->cache);
        fvm_gles_release_depth_cache(current ? fvm_egl_gl(owner) : 0, &engine->depthCache);
        fvm_gles_preview_release(current ? fvm_egl_gl(owner) : 0, engine->preview);
        if (current)
        {
            fvm_egl_leave(owner);
        }
        fvm_egl_close(owner);
        delete engine;
        device->accelerator = 0;
    }
#endif
    device->renderer.gles = 0;
    device->renderer.hardware = 0;
}


/* EN/RU: Contract/Договор — graphics_acceleration.h. */
extern "C" int fvm_graphics_accelerator_draw(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count)
{
#ifdef FVM_STAGE3D_GLES
    FVM_GraphicsDevice *device = target->device;
    FvmAccelerator *engine = device->accelerator;
    if (!fvm_egl_enter(engine->owner))
    {
        describe(device->renderer.status, "Lost EGL binding, CPU until recreation");
        fvm_graphics_accelerator_drop(device);
        return 0;
    }
    const char *error = fvm_gles_batch(engine, target, indices, first, count);
    fvm_egl_leave(engine->owner);
    if (error)
    {
        describe(device->renderer.status, error);
        return 0;
    }
    return 1;
#else
    (void)target;
    (void)indices;
    (void)first;
    (void)count;
    return 0;
#endif
}

/* EN: Probe on detached state; do not destroy live storage on strict failure.
 * RU: Проверить на отдельном состоянии; при строгом отказе сохранить живое. */
extern "C" FVM_Result fvm_graphics_accelerator_switch(FVM_GraphicsDevice *device, int policy)
{
    FVM_GraphicsDevice candidate;
    std::memset(&candidate, 0, sizeof(candidate));
    fvm_graphics_accelerate(&candidate, policy);
    if (policy == FVM_STAGE3D_GLES3 && !candidate.renderer.hardware)
    {
        fvm_graphics_accelerator_drop(&candidate);
        return FVM_UNSUPPORTED;
    }
    candidate.renderer.cpu_draws = device->renderer.cpu_draws;
    candidate.renderer.gles_draws = device->renderer.gles_draws;
    fvm_graphics_accelerator_drop(device);
    device->renderer = candidate.renderer;
    device->accelerator = candidate.accelerator;
    return FVM_OK;
}

/* EN/RU: Contract/Договор — preview_mesh.hpp. */
bool fvm_graphics_preview(FVM_GraphicsDevice *device,
    const FvmPreviewVertex *vertices, size_t count, const FvmPreviewCamera &camera,
    unsigned int width, unsigned int height, bool transparent, unsigned char *pixels, bool wire,
    const FvmPreviewRect *region, uint64_t revision, const FvmBitmapSkin *skin)
{
#ifdef FVM_STAGE3D_GLES
    FvmAccelerator *engine = device->accelerator;
    if (!engine || !pixels)
    {
        return false;
    }
    if (!fvm_egl_enter(engine->owner))
    {
        describe(device->renderer.status, "Lost preview EGL binding");
        fvm_graphics_accelerator_drop(device);
        return false;
    }
    const FvmGl *gl = fvm_egl_gl(engine->owner);
    const bool success = fvm_gles_preview_draw(gl, engine->preview,
        vertices, count, camera, width, height, transparent, pixels, wire, region, revision, 0, skin);
    if (!success)
    {
        fvm_gles_preview_release(gl, engine->preview);
        describe(device->renderer.status, "Model preview GLES failed, reference retry");
    }
    fvm_egl_leave(engine->owner);
    return success;
#else
    (void)device;
    (void)vertices;
    (void)count;
    (void)camera;
    (void)width;
    (void)height;
    (void)transparent;
    (void)pixels;
    (void)wire;
    (void)region;
    (void)revision;
    (void)skin;
    return false;
#endif
}


/* EN/RU: Contract/Договор — graphics_acceleration.h. */
extern "C" void fvm_graphics_skin_stats(const FVM_GraphicsDevice *device, size_t *draws, size_t *uploads)
{
    *draws = 0;
    *uploads = 0;
#ifdef FVM_STAGE3D_GLES
    if (device && device->accelerator)
    {
        *draws = device->accelerator->preview.skin_draws;
        *uploads = device->accelerator->preview.skin_uploads;
    }
#else
    (void)device;
#endif
}

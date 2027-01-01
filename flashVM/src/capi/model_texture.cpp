/* Copyright (c) 2027 bhgv
 * [GC:] EN: Direct host texture presentation with GPU fences and a private
 * EGL producer. No retained VM pointers and no readback through BitmapData.
 * RU: Текстура для хоста через барьеры GPU и отдельный контекст EGL.
 * Без сохранения указателей VM и без чтения через BitmapData.
 */
#include "flashvm/model_texture.h"
#include "preview_bounds.hpp"
#include "../standard/bitmap_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include <new>
#ifdef FVM_STAGE3D_GLES
#include "gles/preview.hpp"
#include "../../ports/gles/egl_shared.hpp"


/* EN: No VM context is retained. The renderer can serve models from different
 * owners in sequence by comparing actual geometry rather than owner-local IDs.
 * RU: Контекст VM не сохраняется. Последовательные модели разных владельцев
 * сравниваются по самой геометрии, локальные номера не используются. */
struct FVM_ModelTexture
{
    FvmEgl *producer;      /* Shared private context / Общий закрытый контекст. */
    FvmGlesPreview cache;  /* Owned names and exact VBO copy / Имена и копия VBO. */
    bool lost;             /* Unusable after sync loss / Сбой синхронизации. */
};
#endif


/* EN/RU: Contract/Договор — flashvm/model_texture.h. */
extern "C" FVM_Result fvm_model_texture_open(FVM_ModelTexture **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STAGE3D_GLES
    FVM_ModelTexture *renderer = new (std::nothrow) FVM_ModelTexture();
    if (!renderer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    renderer->producer = fvm_egl_open_shared();
    if (!renderer->producer)
    {
        delete renderer;
        return FVM_UNSUPPORTED;
    }
    *out = renderer;
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}


/* [GC:] EN/RU: Contract/Договор — flashvm/model_texture.h. */
extern "C" FVM_Result fvm_model_texture_draw(FVM_ModelTexture *renderer,
    FVM_Context *context, FVM_Object *bitmap, const double *values, int wire, unsigned int *texture)
{
    FvmPreviewCamera camera;
    if (!renderer || !context || !bitmap || bitmap->owner != context || !texture ||
        (wire != 0 && wire != 1) || !values || !fvm_preview::make_camera(values, camera) ||
        context->destroying || context->gc_collecting || context->gc_releasing ||
        context->swf_advancing || context->swf_importing || context->avm2_running ||
        context->avm2_loading || context->script_depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STAGE3D_GLES
    if (renderer->lost)
    {
        return FVM_ERROR;
    }
    if (!fvm_egl_host_current(renderer->producer))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_BitmapState *state = fvm_bitmap_pixels(bitmap);
    if (!state || state->disposed || state->deferred || !state->width || !state->height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (state->preview_vertices.empty())
    {
        return FVM_NOT_FOUND;
    }
    FVM_NativeCallGuard guard(context);
    FVM_ObjectRootScope root(context, bitmap);
    const FvmPreviewVertex *vertices = state->preview_vertices.begin();
    const size_t count = state->preview_vertices.size();
    FvmPreviewRect region;
    const unsigned long bound = state->preview_projection.empty() ?
        fvm_preview::samples(camera, vertices, count, state->width, state->height, wire != 0, region) :
        fvm_preview::samples_indexed(camera, vertices, count, state->preview_corner_points.begin(),
            state->preview_first_corners.begin(), state->preview_projection.size(),
            state->preview_projection.begin(), state->width, state->height, wire != 0, region);
    if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES)
    {
        return FVM_UNSUPPORTED;
    }
    if (!fvm_egl_producer_enter(renderer->producer))
    {
        renderer->lost = true;
        return FVM_ERROR;
    }
    const FvmGl *gl = fvm_egl_gl(renderer->producer);
    const bool success = fvm_gles_preview_draw(gl, renderer->cache, vertices, count,
        camera, state->width, state->height, state->transparent, 0, wire != 0);
    if (!success)
    {
        fvm_gles_preview_release(gl, renderer->cache);
    }
    renderer->lost = !fvm_egl_producer_leave(renderer->producer);
    if (!success || renderer->lost)
    {
        return FVM_ERROR;
    }
    *texture = renderer->cache.color;
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: Contract/Договор — flashvm/model_texture.h. */
extern "C" void fvm_model_texture_close(FVM_ModelTexture *renderer)
{
#ifdef FVM_STAGE3D_GLES
    if (renderer)
    {
        FvmEgl *owner = renderer->producer;
        const bool current = fvm_egl_enter(owner);
        fvm_gles_preview_release(current ? fvm_egl_gl(owner) : 0, renderer->cache);
        fvm_egl_close(owner);
        delete renderer;
    }
#else
    (void)renderer;
#endif
}

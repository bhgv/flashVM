/* Copyright (c) 2027 bhgv
 * [GC:] EN: Direct host texture presentation with GPU fences and a private
 * EGL producer. No retained VM pointers and no readback through BitmapData.
 * RU: Текстура для хоста через барьеры GPU и отдельный контекст EGL.
 * Без сохранения указателей VM и без чтения через BitmapData.
 */
#include "model_texture_host.h"
#include "preview_skin_bounds.hpp"
#include <cstring>
#include "../standard/bitmap_preview_model.hpp"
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
    fvm_detail::vector<FvmSkinPoint> points; /* Exact bind inputs / Копия точек и весов. */
    fvm_detail::vector<FvmSkinFace> faces;   /* Exact topology / Копия граней. */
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


/* EN/RU: Contract/Договор — model_texture_host.h. */
extern "C" int fvm_model_texture_hardware(const FVM_ModelTexture *renderer)
{
#ifdef FVM_STAGE3D_GLES
    return renderer && !renderer->lost && !fvm_egl_software(renderer->producer);
#else
    (void)renderer;
    return 0;
#endif
}


/* [GC:] EN: Validate a rooted model once for both host targets. A null
 * output selects the host binding. Sample it before switching contexts.
 * RU: Общая проверка закреплённой модели. При нулевом выходе получить
 * привязку хоста до переключения контекста. */
static FVM_Result draw_model(FVM_ModelTexture *renderer, FVM_Context *context, FVM_Object *bitmap,
    const double *values, int wire, unsigned int *texture)
{
    FvmPreviewCamera camera;
    if (!renderer || !context || !bitmap || bitmap->owner != context ||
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
    FvmPreviewRect region = {0,0,0,0};
    FvmBitmapSkin &skin = state->skin;
    const bool rig = !skin.palette.empty() &&
        fvm_preview::skin_samples(skin, camera, state->width, state->height, wire != 0, region) <= FVM_GRAPHICS_DRAW_MAX_SAMPLES;
    try
    {
        if (rig)
        {
            /* EN: A producer may receive equal revision numbers from unrelated VMs.
             * Check bind inputs before allowing reuse without another driver upload.
             * RU: У разных VM номера ревизий совпадают. Сверить исходные данные
             * перед повторным использованием буфера без загрузки в драйвер. */
            if (renderer->cache.skin_revision != skin.revision || renderer->points.size() != skin.points.size() ||
                renderer->faces.size() != skin.faces.size() ||
                std::memcmp(renderer->points.begin(),skin.points.begin(),skin.points.size()*sizeof(FvmSkinPoint)) ||
                std::memcmp(renderer->faces.begin(),skin.faces.begin(),skin.faces.size()*sizeof(FvmSkinFace)))
            {
                renderer->cache.skin_revision = 0;
                renderer->points = skin.points;
                renderer->faces = skin.faces;
            }
        }
        else if (!skin.palette.empty() && !fvm_materialize_skin(state,skin.palette))
        {
            return FVM_UNSUPPORTED;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
    const FvmPreviewVertex *vertices = state->preview_vertices.begin();
    const size_t count = state->preview_vertices.size();
    const unsigned long bound = rig ? 0 : state->preview_projection.empty() ?
        fvm_preview::samples(camera, vertices, count, state->width, state->height, wire != 0, region) :
        fvm_preview::samples_indexed(camera, vertices, count, state->preview_corner_points.begin(),
            state->preview_first_corners.begin(), state->preview_projection.size(),
            state->preview_projection.begin(), state->width, state->height, wire != 0, region);
    if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES)
    {
        return FVM_UNSUPPORTED;
    }
    const FvmGl *gl = fvm_egl_gl(renderer->producer);
    GLint attachment = 0;
    if (!texture)
    {
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &attachment);
        if (!attachment || static_cast<GLuint>(attachment) == renderer->cache.color ||
            static_cast<GLuint>(attachment) == renderer->cache.depth)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!fvm_egl_producer_enter(renderer->producer))
    {
        renderer->lost = true;
        return FVM_ERROR;
    }
    const bool success = fvm_gles_preview_draw(gl, renderer->cache, vertices, count,
        camera, state->width, state->height, state->transparent, 0, wire != 0, 0, 0, static_cast<GLuint>(attachment),
        rig ? &skin : 0);
    if (!success)
    {
        fvm_gles_preview_release(gl, renderer->cache);
    }
    renderer->lost = !fvm_egl_producer_leave(renderer->producer);
    if (!success || renderer->lost)
    {
        return FVM_ERROR;
    }
    if (texture)
    {
        *texture = renderer->cache.color;
    }
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}


/* [GC:] EN/RU: Contract/Договор — flashvm/model_texture.h. */
extern "C" FVM_Result fvm_model_texture_draw(FVM_ModelTexture *renderer,
    FVM_Context *context, FVM_Object *bitmap, const double *values, int wire, unsigned int *texture)
{
    return texture ? draw_model(renderer, context, bitmap, values, wire, texture) : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: Contract/Договор — model_texture_host.h. */
extern "C" FVM_Result fvm_model_texture_draw_bound(FVM_ModelTexture *renderer, FVM_Context *context,
    FVM_Object *bitmap, const double *camera, int wire)
{
    return draw_model(renderer, context, bitmap, camera, wire, 0);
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


/* EN/RU: Contract/Договор — model_texture_host.h. */
extern "C" void fvm_model_texture_route(FVM_Context *context, int path)
{
    if (context)
    {
        context->stage3d_host.presentation = path == 4 || path == 5 ?
            path | (context->stage3d_host.presentation & FVM_MODEL_DIRTY) : 0;
    }
}


/* EN/RU: Contract/Договор — model_texture_host.h. */
extern "C" int fvm_model_texture_dirty(FVM_Context *context, int acknowledge)
{
    if (!context || !(context->stage3d_host.presentation & FVM_MODEL_DIRTY))
    {
        return 0;
    }
    if (acknowledge)
    {
        context->stage3d_host.presentation &= ~FVM_MODEL_DIRTY;
    }
    return 1;
}

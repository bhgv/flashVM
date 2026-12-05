/* Copyright (c) 2026 bhgv
 * EN: Present cached MovieClip layers, with an ordinary software-raster fallback.
 * RU: Вывод кэшированных слоёв MovieClip с обычным программным резервом.
 */
#define CLUTTER_DISABLE_DEPRECATION_WARNINGS 1 /* Use the fork's texture actor API. */
#include "layer_view.h"
#include "flashvm/host.h"
#include <stdlib.h>
#include <string.h>


/* EN: Create one initially hidden texture at the end of the painter order.
 * RU: Создать скрытую текстуру в конце порядка рисования. */
static ClutterActor *texture(ClutterActor *stage)
{
    ClutterActor *actor = clutter_texture_new(); /* Stage will adopt the floating reference. */
    if (actor)
    {
        clutter_actor_add_child(stage, actor); /* Add in the same order as FlashVM's descriptors. */
        clutter_actor_hide(actor);             /* Expose it only after supplying pixels. */
    }
    return actor;
}


/* EN: Copy borrowed pixels into one texture and set its local allocation.
 * RU: Скопировать заимствованные пиксели в текстуру, установить её локальный размер. */
static FVM_Result upload(LayerView *view, ClutterActor *actor, const unsigned char *pixels,
    unsigned width, unsigned height, size_t stride)
{
    GError *error = NULL;         /* Clutter owns the diagnostic until transfer to this caller. */
    const gboolean ok = clutter_texture_set_from_rgb_data(CLUTTER_TEXTURE(actor), pixels, TRUE,
        width, height, (gint)stride, FVM_HOST_RGBA_BYTES, CLUTTER_TEXTURE_NONE, &error); /* Upload straight RGBA. */
    if (error)
    {
        g_warning("FlashVM texture upload: %s", error->message); /* Retain the SDK diagnostic for debugging. */
        g_error_free(error);                                     /* This call owns the error. */
    }
    if (!ok)
    {
        return FVM_ERROR;
    }
    clutter_actor_set_size(actor, (gfloat)width, (gfloat)height); /* Allocation stays local when the actor moves. */
    ++view->uploads;                                            /* Count actual uploads, never changes of pose. */
    return FVM_OK;
}


/* EN: Apply local-to-stage pose and opacity only to the compositor.
 * RU: Передать преобразование и прозрачность только композитору. */
static void place(ClutterActor *actor, const FVM_HostLayer *layer)
{
    gfloat values[16] = {0}; /* Column-major affine embedded in a 3D identity matrix. */
    ClutterMatrix matrix;   /* Clutter copies the matrix before this call returns. */
    values[0] = (gfloat)layer->world.xx;  /* Local X basis, stage X component. */
    values[1] = (gfloat)layer->world.yx;  /* Local X basis, stage Y component. */
    values[4] = (gfloat)layer->world.xy;  /* Local Y basis, stage X component. */
    values[5] = (gfloat)layer->world.yy;  /* Local Y basis, stage Y component. */
    values[10] = 1;                      /* Preserve local Z. */
    values[12] = (gfloat)layer->world.x0; /* Translation in stage X. */
    values[13] = (gfloat)layer->world.y0; /* Translation in stage Y. */
    values[15] = 1;                      /* Preserve homogeneous coordinates. */
    clutter_matrix_init_from_array(&matrix, values);       /* Read the fully initialized values. */
    clutter_actor_set_transform(actor, &matrix);           /* Move or scale without an upload. */
    clutter_actor_set_opacity(actor, layer->opacity);       /* Blend the texture as one surface. */
    if (layer->visible)
    {
        clutter_actor_show(actor); /* Give the stage a paintable actor. */
    }
    else
    {
        clutter_actor_hide(actor); /* Retain the texture while the MovieClip is hidden. */
    }
}


/* EN: Hide every cached actor from first onward while retaining its texture.
 * RU: Скрыть актёров от first, сохранив их текстуры. */
static void hide_tail(LayerView *view, unsigned first)
{
    unsigned i; /* Only already-created slots require an operation. */
    for (i = first; i < FVM_HOST_LAYER_LIMIT && view->actors[i]; ++i)
    {
        clutter_actor_hide(view->actors[i]); /* Preserve ordered texture slots for the next frame. */
    }
}


/* EN: Rasterize the ordinary scene against a transparent full-frame buffer.
 * RU: Нарисовать обычный кадр в прозрачный полноразмерный буфер. */
static FVM_Result full_frame(LayerView *view, FVM_Context *context, FVM_Object *root)
{
    const size_t stride = (size_t)view->width * FVM_HOST_RGBA_BYTES; /* The fallback packs rows. */
    const size_t bytes = stride * view->height;                    /* Extents were bounded on setup. */
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};                 /* Stage and SWF coordinates match. */
    FVM_RasterSurface surface;                                     /* Borrow the owned buffer for one draw. */
    FVM_Result result;                                             /* Preserve the real failure if drawing fails. */
    if (!view->pixels)
    {
        view->pixels = (unsigned char *)malloc(bytes); /* Allocate only if the fallback is needed. */
        if (!view->pixels)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (!view->flat)
    {
        view->flat = texture(view->stage); /* Stage owns this texture too. */
        if (!view->flat)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    memset(view->pixels, 0, bytes);  /* Give unpainted stage pixels transparent RGBA. */
    surface.pixels = view->pixels;
    surface.width = view->width;
    surface.height = view->height;
    surface.stride = stride;
    result = fvm_movieclip_render_view(context, root, &surface, &identity); /* Keep all original display semantics. */
    if (result == FVM_OK)
    {
        result = upload(view, view->flat, surface.pixels, surface.width, surface.height, surface.stride);
    }
    if (result == FVM_OK)
    {
        hide_tail(view, 0);              /* Present the software result as the only image. */
        clutter_actor_show(view->flat);
    }
    return result;
}


/* EN/RU: See layer_view.h. / См. layer_view.h. */
FVM_Result layer_view_init(LayerView *view, ClutterActor *stage, unsigned width, unsigned height)
{
    if (!view || !stage || !width || !height || width > 4096 || height > 4096)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(view, 0, sizeof(*view)); /* Establish empty slots and no borrowed pixels. */
    view->stage = stage;
    view->width = width;
    view->height = height;
    return fvm_host_layers_create(&view->cache);
}


/* EN/RU: See layer_view.h. / См. layer_view.h. */
void layer_view_release(LayerView *view)
{
    fvm_host_layers_destroy(view->cache); /* Stage destruction independently releases GPU resources. */
    free(view->pixels);
}


/* EN/RU: See layer_view.h. / См. layer_view.h. */
FVM_Result layer_view_present(LayerView *view, FVM_Context *context, FVM_Object *root)
{
    FVM_HostLayer image;  /* Borrow descriptors only while the cache's frame stays current. */
    unsigned i;           /* Actor index tracks painter order. */
    FVM_Result result = fvm_host_layers_update(view->cache, context, root);
    if (result == FVM_UNSUPPORTED)
    {
        return full_frame(view, context, root); /* Preserve original composition when promotion is unavailable. */
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (i = 0; (result = fvm_host_layers_get(view->cache, i, &image)) == FVM_OK; ++i)
    {
        if (!view->actors[i])
        {
            view->actors[i] = texture(view->stage); /* Append a previously unused painter slot. */
            if (!view->actors[i])
            {
                return FVM_OUT_OF_MEMORY;
            }
        }
        if (view->revisions[i] != image.revision)
        {
            result = upload(view, view->actors[i], image.pixels, image.width, image.height, image.stride);
            if (result != FVM_OK)
            {
                return result;
            }
            view->revisions[i] = image.revision; /* Store the revision only once the upload succeeds. */
        }
        place(view->actors[i], &image); /* Composition is independent of the upload branch. */
    }
    if (result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (view->flat)
    {
        clutter_actor_hide(view->flat); /* Suppress the old full-frame fallback. */
    }
    hide_tail(view, i);
    return FVM_OK;
}

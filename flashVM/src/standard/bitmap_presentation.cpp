/* Copyright (c) 2026 bhgv
 * EN: Keep a BitmapData's public pixel storage separate from its locked picture.
 * RU: Разделить пиксели BitmapData и видимый растр во время блокировки.
 */
#include "bitmap_state.hpp"
#include "flashvm/stage.h"
#include <new>


/* EN/RU: See bitmap_state.hpp. / См. bitmap_state.hpp. */
FVM_Result fvm_bitmap_lock_picture(FVM_Object &object, bool lock)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&object);
    if (!bitmap || bitmap->disposed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!lock)
    {
        if (!bitmap->locked_picture)
        {
            return FVM_OK;
        }
        delete bitmap->locked_picture;
        bitmap->locked_picture = 0;
        return fvm_stage_request_update(object.owner);
    }
    if (bitmap->locked_picture)
    {
        return FVM_OK;
    }
    const size_t limit = object.owner->runtime->config.memory_limit_bytes;
    if (limit && bitmap->pixels.size() > limit / 2)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_BitmapState *picture = new (std::nothrow) FVM_BitmapState;
    if (!picture)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        picture->pixels = bitmap->pixels;
    }
    catch (const std::bad_alloc &)
    {
        delete picture;
        return FVM_OUT_OF_MEMORY;
    }
    picture->width = bitmap->width;
    picture->height = bitmap->height;
    picture->transparent = bitmap->transparent;
    picture->disposed = false;
    bitmap->locked_picture = picture;
    return FVM_OK;
}


/* EN/RU: See bitmap_state.hpp. / См. bitmap_state.hpp. */
FVM_Result fvm_bitmap_publish_write(FVM_Object &object)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&object);
    if (bitmap)
    {
        bitmap->preview_layer = 0;
        bitmap->preview_admission = 0;
    }
    return bitmap && bitmap->locked_picture ? FVM_OK : fvm_stage_request_update(object.owner);
}

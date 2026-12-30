/* Copyright (c) 2026 bhgv
 * [GC:] EN: Edit a callback-rooted BitmapData through a private word array and
 * exact dirty pixel mask. No native VM pixel address crosses into the extension.
 * RU: Изменять удерживаемый BitmapData через отдельный массив слов и точную
 * маску правок. Адрес пикселей VM не передаётся расширению.
 */
#include "fre_frame.hpp"
#include "../standard/bitmap_state.hpp"
#include <new>
#include <cstring>

namespace fvm_fre
{


/* [GC:] EN/RU: Contract in fre_frame.hpp. / Договор в fre_frame.hpp. */
bool bitmap_argument(FVM_Context *owner, const FVM_Value &value)
{
    return owner && value.type == FVM_VALUE_OBJECT && value.object &&
        value.object->owner == owner && fvm_bitmap_pixels(value.object);
}
}

namespace
{


/* [GC:] EN: Resolve a rooted bitmap token on its callback thread. Keep out
 * unchanged on failure. Reject non-bitmap tokens even if acquired elsewhere.
 * RU: Найти удерживаемый токен bitmap в потоке обработчика. Не менять out
 * при отказе. Отклонить другие типы токенов. */
FREResult resolve(FREObject object, const FVM_Value *&out)
{
    fvm_fre::Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    const FVM_Value *value = frame->find(object);
    if (!value)
    {
        return FRE_INVALID_OBJECT;
    }
    if (!fvm_fre::bitmap_argument(frame->owner, *value))
    {
        return FRE_TYPE_MISMATCH;
    }
    out = value;
    return FRE_OK;
}


/* [GC:] EN: Return a complete writable bitmap, with bounded dimensions.
 * RU: Вернуть полный изменяемый растр с ограниченными размерами. */
FVM_BitmapState *live(const FVM_Value &value)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(value.object);
    if (!bitmap || bitmap->disposed || !bitmap->width || !bitmap->height ||
        bitmap->width > FVM_BITMAP_MAX_EXTENT || bitmap->height > FVM_BITMAP_MAX_EXTENT ||
        bitmap->pixels.size() != static_cast<size_t>(bitmap->width)*bitmap->height*4U)
    {
        return 0;
    }
    return bitmap;
}


/* [GC:] EN: Stage the bitmap words and exact mask within the callback's shared
 * payload budget. The returned Frame pointer is borrowed only on success.
 * RU: Подготовить слова bitmap и точную маску в общем бюджете вызова.
 * Ссылку на Frame заимствовать только при успехе. */
FREResult acquire(FREObject object, const void *out, fvm_fre::Frame *&view)
{
    fvm_fre::Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!out)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *value = 0;
    FREResult rc = resolve(object, value);
    if (rc != FRE_OK)
    {
        return rc;
    }
    const FVM_BitmapState *bitmap = live(*value);
    if (!bitmap)
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t count = static_cast<size_t>(bitmap->width)*bitmap->height;
    const size_t mask = (count+7U)/8U;
    const size_t need = count*sizeof(uint32_t)+mask;
    if (need > frame->available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    uint32_t *words = new (std::nothrow) uint32_t[count];
    uint8_t *dirty = new (std::nothrow) uint8_t[mask];
    if (!words || !dirty)
    {
        delete[] words;
        delete[] dirty;
        return FRE_INSUFFICIENT_MEMORY;
    }
    std::memset(dirty, 0, mask);
    const unsigned char *rgba = bitmap->pixels.begin();
    for (size_t i = 0; i < count; ++i, rgba += 4)
    {
        words[i] = (static_cast<uint32_t>(bitmap->transparent ? rgba[3] : 255U)<<24) |
            (static_cast<uint32_t>(rgba[0])<<16) | (static_cast<uint32_t>(rgba[1])<<8) | rgba[2];
    }
    frame->acquired = object;
    frame->bitmap = words;
    frame->dirty = dirty;
    frame->width = bitmap->width;
    frame->height = bitmap->height;
    frame->alpha = bitmap->transparent;
    frame->marked = false;
    frame->extent = need;
    frame->available -= need;
    view = frame;
    return FRE_OK;
}


/* EN: Verify exact active bitmap token before accepting a mark or release.
 * RU: Проверить точный активный токен bitmap перед отметкой или освобождением. */
FREResult active(FREObject object, const FVM_Value *&value)
{
    FREResult rc = resolve(object, value);
    if (rc != FRE_OK)
    {
        return rc;
    }
    return fvm_fre::current->acquired == object && fvm_fre::current->bitmap ? FRE_OK : FRE_ILLEGAL_STATE;
}
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREAcquireBitmapData(FREObject object, FREBitmapData *out)
{
    fvm_fre::Frame *view = 0;
    const FREResult rc = acquire(object, out, view);
    if (rc == FRE_OK)
    {
        const FREBitmapData next = {view->width, view->height, view->alpha ? 1U : 0U, 0U, view->width, view->bitmap};
        *out = next;
    }
    return rc;
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREAcquireBitmapData2(FREObject object, FREBitmapData2 *out)
{
    fvm_fre::Frame *view = 0;
    const FREResult rc = acquire(object, out, view);
    if (rc == FRE_OK)
    {
        const FREBitmapData2 next = {view->width, view->height, view->alpha ? 1U : 0U, 0U, view->width, 0U, view->bitmap};
        *out = next;
    }
    return rc;
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREInvalidateBitmapDataRect(FREObject object, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height)
{
    const FVM_Value *value = 0;
    const FREResult rc = active(object, value);
    if (rc != FRE_OK)
    {
        return rc;
    }
    fvm_fre::Frame *frame = fvm_fre::current;
    if (x > frame->width || y > frame->height || width > frame->width-x || height > frame->height-y)
    {
        return FRE_INVALID_ARGUMENT;
    }
    for (uint32_t row = y; row < y+height; ++row)
    {
        for (uint32_t col = x; col < x+width; ++col)
        {
            const size_t i = static_cast<size_t>(row)*frame->width + col;
            frame->dirty[i/8U] |= static_cast<uint8_t>(1U<<(i%8U));
        }
    }
    if (width && height)
    {
        frame->marked = true;
    }
    return FRE_OK;
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREReleaseBitmapData(FREObject object)
{
    const FVM_Value *value = 0;
    const FREResult rc = active(object, value);
    if (rc != FRE_OK)
    {
        return rc;
    }
    fvm_fre::Frame *frame = fvm_fre::current;
    FVM_BitmapState *bitmap = live(*value);
    if (!bitmap || bitmap->width != frame->width || bitmap->height != frame->height ||
        bitmap->transparent != frame->alpha)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (frame->marked)
    {
        if (fvm_bitmap_publish_write(*value->object) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const size_t count = static_cast<size_t>(frame->width)*frame->height;
        unsigned char *rgba = bitmap->pixels.begin();
        for (size_t i = 0; i < count; ++i, rgba += 4)
        {
            if (frame->dirty[i/8U] & (1U<<(i%8U)))
            {
                const uint32_t word = frame->bitmap[i];
                rgba[0] = static_cast<unsigned char>(word>>16);
                rgba[1] = static_cast<unsigned char>(word>>8);
                rgba[2] = static_cast<unsigned char>(word);
                rgba[3] = frame->alpha ? static_cast<unsigned char>(word>>24) : 255U;
            }
        }
    }
    delete[] frame->bitmap;
    delete[] frame->dirty;
    frame->bitmap = 0;
    frame->dirty = 0;
    frame->available += frame->extent;
    frame->extent = 0;
    frame->acquired = 0;
    return FRE_OK;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Edit a callback-rooted BitmapData through a private word array and
 * exact dirty pixel mask. No native VM pixel address crosses into the extension.
 * RU: Изменять удерживаемый BitmapData через отдельный массив слов и точную
 * маску правок. Адрес пикселей VM не передаётся расширению.
 */
#include "fre_bitmap_members.hpp"
#include "fre_byte_properties.hpp"
#include "../avm2/bitmap_difference.hpp"
#include "../avm2/bitmap_hit.hpp"
#include "../avm2/bitmap_argb.hpp"
#include "../avm2/byte_array_shared.hpp"
#include "fre_collections.hpp"
#include "../avm2/byte_array.hpp"
#include "../core/object_root_scope.hpp"
#include "../avm2/byte_array_integer.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/bitmap_transfer.hpp"
#include "../standard/bitmap_region.hpp"
#include "../standard/bitmap_ops.hpp"
#include "../standard/bitmap_threshold.hpp"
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
    if (!bitmap || bitmap->disposed || bitmap->deferred || !bitmap->width || !bitmap->height ||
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


namespace fvm_fre
{
namespace
{


/* EN: Match the stable native bitmap callback IDs used by graph restore.
 * RU: Сверять постоянные номера функций bitmap из восстановления графа. */
enum BitmapCallback
{
    CloneImage = 1510,   /* clone */
    ReadRGB = 1512,      /* getPixel */
    ReadARGB = 1513,     /* getPixel32 */
    WriteRGB = 1514,     /* setPixel */
    WriteARGB = 1515,    /* setPixel32 */
    FillImage = 1516,    /* fillRect */
    CopyChannel = 1519,  /* copyChannel */
    MergeImage = 1544,   /* merge */
    HitImage = 1546,     /* hitTest */
    CopyImage = 1520,    /* copyPixels */
    ScrollImage = 1517,  /* scroll */
    FloodImage = 1541,   /* floodFill */
    BoundsImage = 1542,  /* getColorBoundsRect */
    ThresholdImage = 1543, /* threshold */
    WidthGetter = 1530,  /* width */
    HeightGetter = 1531, /* height */
    AlphaGetter = 1532   /* transparent */
};


/* [GC:] EN: Require an unshadowed name on the first prototype of a rooted
 * bitmap. The caller separately compares its exact native callback.
 * RU: Для удерживаемого bitmap допускать только незатенённое имя первого
 * прототипа. Вызывающий отдельно сверяет встроенную функцию. */
const FVM_Object *bitmap_prototype(const FVM_Object &object, const char *name)
{
    const FVM_Object *base = object.prototype;
    if (!base || base->owner != object.owner || object.metatable || base->metatable ||
        object.properties.get(name) || object.watchers.get_entry(name) || object.accessors.get_entry(name) ||
        object.methods.find(name) != object.methods.end() || base->properties.get(name) ||
        base->watchers.get_entry(name))
    {
        return 0;
    }
    return base;
}

#include "fre_bitmap_compare.inc"
#include "fre_bitmap_operations.inc"
#include "fre_bitmap_transfer.inc"
#include "fre_bitmap_hit.inc"
#include "fre_bitmap_threshold.inc"
#include "fre_bitmap_argb.inc"
}


/* [GC:] EN/RU: See fre_bitmap_members.hpp. / См. fre_bitmap_members.hpp. */
FREResult bitmap_property(const FVM_Value &value, const char *name, bool write, FVM_Value &out)
{
    if (!live(value))
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Object *base = bitmap_prototype(*value.object,name);
    const unsigned long id = !std::strcmp(name,"width") ? WidthGetter :
        !std::strcmp(name,"height") ? HeightGetter : !std::strcmp(name,"transparent") ? AlphaGetter : 0;
    if (!base || !id || base->methods.find(name) != base->methods.end() || !base->accessors.get_entry(name))
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_AccessorEntry &entry = base->accessors.get_entry(name)->second;
    if (entry.setter || !entry.getter || fvm_bitmap_callback_id(entry.getter) != id)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (write)
    {
        return FRE_READ_ONLY;
    }
    FVM_ExecutionWorkScope work(value.object->owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    return entry.getter(value.object->owner,value.object,0,0,&out,0) == FVM_OK ? FRE_OK : FRE_ILLEGAL_STATE;
}


/* [GC:] EN/RU: See fre_bitmap_members.hpp. / См. fre_bitmap_members.hpp. */
FREResult bitmap_method(Frame &frame, const FVM_Value &value, const char *name,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    const FVM_BitmapState *bitmap = live(value);
    if (!bitmap)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Object *base = bitmap_prototype(*value.object,name);
    const bool compare = !std::strcmp(name,"compare");
    if (base && (compare || !std::strcmp(name,"getPixels") || !std::strcmp(name,"setPixels")))
    {
        /* EN: AVM2 intrinsics have no standard-method slot. Reject any
         * prototype override instead of treating it as a builtin.
         * RU: У встроенных операций AVM2 нет записи в таблице стандартных
         * методов. Отклонить переопределение в прототипе. */
        const fvm_detail::map<fvm_detail::string,FVM_NativeEntry>::const_iterator native =
            base->methods.find("getPixel32");
        if (base->accessors.get_entry(name) || base->methods.find(name) != base->methods.end() ||
            native == base->methods.end() || fvm_bitmap_callback_id(native->second.callback) != ReadARGB)
        {
            return FRE_NO_SUCH_NAME;
        }
        if (compare)
        {
            return compare_image(frame,*bitmap,argc,argv,out);
        }
        return exchange_argb(frame,*value.object,name[0] == 's',argc,argv,out);
    }
    const unsigned long id = !std::strcmp(name,"getPixel") ? ReadRGB :
        !std::strcmp(name,"getPixel32") ? ReadARGB : !std::strcmp(name,"setPixel") ? WriteRGB :
        !std::strcmp(name,"setPixel32") ? WriteARGB : !std::strcmp(name,"clone") ? CloneImage :
        !std::strcmp(name,"fillRect") ? FillImage : !std::strcmp(name,"copyPixels") ? CopyImage :
        !std::strcmp(name,"copyChannel") ? CopyChannel : !std::strcmp(name,"merge") ? MergeImage :
        !std::strcmp(name,"hitTest") ? HitImage :
        !std::strcmp(name,"threshold") ? ThresholdImage :
        !std::strcmp(name,"getColorBoundsRect") ? BoundsImage :
        !std::strcmp(name,"scroll") ? ScrollImage : !std::strcmp(name,"floodFill") ? FloodImage : 0;
    if (!id || !base || base->accessors.get_entry(name))
    {
        return FRE_NO_SUCH_NAME;
    }
    const fvm_detail::map<fvm_detail::string,FVM_NativeEntry>::const_iterator member = base->methods.find(name);
    if (member == base->methods.end() || fvm_bitmap_callback_id(member->second.callback) != id)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (id == HitImage)
    {
        return hit_image(frame, *bitmap, argc, argv, out);
    }
    if (id == ThresholdImage)
    {
        return threshold_image(frame,*value.object,argc,argv,out);
    }
    if (id == BoundsImage)
    {
        return color_bounds(frame,*bitmap,argc,argv,out);
    }
    if (id == CopyChannel || id == MergeImage)
    {
        return edit_channels(frame,*value.object,id == MergeImage,argc,argv,out);
    }
    if (id == FillImage || id == CopyImage)
    {
        return edit_region(frame,*value.object,id == FillImage,argc,argv,out);
    }
    const bool write = id == WriteRGB || id == WriteARGB || id == ScrollImage || id == FloodImage;
    const unsigned int expected = id == CloneImage ? 0U : write && id != ScrollImage ? 3U : 2U;
    if (argc != expected)
    {
        return FRE_INVALID_ARGUMENT;
    }
    FVM_Value args[3];
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *argument = frame.find(argv[i]);
        if (!argument)
        {
            return FRE_INVALID_OBJECT;
        }
        uint32_t bits = 0;
        if (!fvm_avm2::exact_byte_integer(*argument,i < 2U,bits))
        {
            return FRE_TYPE_MISMATCH;
        }
        args[i] = *argument;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (id == CloneImage)
    {
        return clone_bitmap(frame, work, *bitmap, out);
    }
    const double x = args[0].number, y = args[1].number;
    const bool inside = id == ScrollImage ?
        (x != 0 || y != 0) && x > -static_cast<double>(bitmap->width) && x < bitmap->width &&
            y > -static_cast<double>(bitmap->height) && y < bitmap->height :
        x >= 0 && x < bitmap->width && y >= 0 && y < bitmap->height;
    if (write && !inside)
    {
        if (out)
        {
            *out = 0;
        }
        return FRE_OK;
    }
    if (id == ScrollImage || id == FloodImage)
    {
        const FREResult cost = bitmap_scratch(frame, work, *bitmap, id == FloodImage);
        if (cost != FRE_OK)
        {
            return cost;
        }
    }
    if (write && fvm_bitmap_publish_write(*value.object) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value result;
    const FVM_Result status = member->second.callback(frame.owner,value.object,argc,args,&result,0);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    if (out && !write)
    {
        if (result.number < 0)
        {
            result.number += FVM_UINT32_MODULUS;
        }
        return frame.store(result,out);
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}
}

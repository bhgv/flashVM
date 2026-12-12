/* Copyright (c) 2026 bhgv
 * [GC:] EN: Scan the shared integer-pixel overlap of a bitmap and a supported hit operand.
 * RU: Проверять пересечение целочисленных пикселей растра с поддерживаемой целью hitTest.
 */
#include "bitmap.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/numeric_words.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/bitmap_state.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const unsigned int InvalidOperand = 2005; /* Player rejects the third argument's kind. */
const unsigned int InvalidBitmap = 2015;  /* Disposed second source. */
const unsigned int AlphaMax = 255;        /* Maximum byte threshold. */
const size_t Channels = 4;                /* Native bytes per pixel. */
const size_t Alpha = 3;                   /* Alpha offset in native RGBA. */
const unsigned int WorkColumns = 256;    /* Maximum columns scanned per work unit. */


/* EN: Read a Point or Rectangle tuple and apply AS3 signed coordinate coercion.
 * RU: Прочитать координаты Point или Rectangle и привести их в знаковый диапазон AS3. */
FVM_Result coordinates(FVM_Object &object, unsigned int count, double *out)
{
    const char *const fields[] = {"x", "y", "width", "height"};
    const FVM_Result result = fvm_geometry_detail::numbers(object.owner, &object, fields, count, out);
    if (result == FVM_OK)
    {
        for (unsigned int i = 0; i < count; ++i)
        {
            out[i] = fvm_numeric_signed_word(fvm_numeric_word(out[i]));
        }
    }
    return result;
}


/* EN: Read the alpha byte at a checked coordinate without invoking script.
 * RU: Прочитать альфа-байт проверенной координаты без вызова скрипта. */
unsigned int alpha_at(const FVM_BitmapState &image, unsigned int x, unsigned int y)
{
    return image.pixels[(static_cast<size_t>(y) * image.width + x) * Channels + Alpha];
}


/* EN: Clip box to first, then scan both sources using box's translated origin.
 * If second is null, only the first bitmap's alpha controls each hit.
 * RU: Обрезать box по first и проверить растр с учётом сдвига box. При
 * отсутствии second проверять только альфу первого изображения. */
FVM_Result overlap(FVM_ExecutionWorkScope &work, const FVM_BitmapState &first, unsigned int threshold,
                   const double *box, const FVM_BitmapState *second, unsigned int second_threshold, FVM_Value &out)
{
    const double left = std::max(0.0, box[0]);
    const double top = std::max(0.0, box[1]);
    const double right = std::min(static_cast<double>(first.width), box[0] + box[2]);
    const double bottom = std::min(static_cast<double>(first.height), box[1] + box[3]);
    if (left >= right || top >= bottom)
    {
        return FVM_OK;
    }
    for (unsigned int y = static_cast<unsigned int>(top); y < static_cast<unsigned int>(bottom); ++y)
    {
        for (unsigned int x = static_cast<unsigned int>(left); x < static_cast<unsigned int>(right); ++x)
        {
            if ((x - static_cast<unsigned int>(left)) % WorkColumns == 0)
            {
                const FVM_Result result = work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            if (alpha_at(first, x, y) >= threshold &&
                (!second || alpha_at(*second, static_cast<unsigned int>(x - box[0]),
                                    static_cast<unsigned int>(y - box[1])) >= second_threshold))
            {
                fvm_value_boolean(&out, true);
                return FVM_OK;
            }
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result bitmap_hit_test(Script &script, FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    fvm_value_boolean(&out, false);
    double origin[2], box[4] = {0, 0, 1, 1};
    FVM_Result result = coordinates(*args[0].object, 2, origin);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value source = args[2];
    const Type kind = bitmap_value_type(context, source);
    unsigned int threshold = static_cast<unsigned int>(std::min(args[1].number, static_cast<double>(AlphaMax)));
    if (kind == PointType || kind == RectangleType)
    {
        result = coordinates(*source.object, kind == PointType ? 2 : 4, box);
        if (kind == PointType)
        {
            threshold = std::max(1U, threshold);
        }
    }
    else if (kind == BitmapDataType || loader_instance(context, BitmapType, source))
    {
        if (kind != BitmapDataType)
        {
            FVM_Value name;
            fvm_value_string(&name, "bitmapData");
            result = read_bitmap_display(*source.object, name, source);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const FVM_BitmapState *second = source.type == FVM_VALUE_OBJECT ? fvm_bitmap_pixels(source.object) : 0;
        if (!second || second->disposed)
        {
            return raise_error(context, NativeArgumentError, "Invalid source BitmapData", InvalidBitmap);
        }
        if (count < 4 || args[3].type == FVM_VALUE_NULL)
        {
            return raise_error(context, NativeTypeError, "BitmapData hit test requires a second origin",
                               FVM_AVM2_DISPLAY_NULL_ARGUMENT);
        }
        FVM_ObjectRootScope root(context, source.type == FVM_VALUE_OBJECT ? source.object : 0);
        result = coordinates(*args[3].object, 2, box);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_BitmapState *first = fvm_bitmap_pixels(&target);
        second = fvm_bitmap_pixels(source.object);
        if (!second || second->disposed)
        {
            return raise_error(context, NativeArgumentError, "Invalid source BitmapData", InvalidBitmap);
        }
        if (!first || first->disposed)
        {
            return FVM_OK;
        }
        box[0] -= origin[0];
        box[1] -= origin[1];
        box[2] = second->width;
        box[3] = second->height;
        const unsigned int other = count == 5 ?
            static_cast<unsigned int>(std::min(args[4].number, static_cast<double>(AlphaMax))) : 1;
        return overlap(script.work, *first, threshold, box, second, other, out);
    }
    else
    {
        return raise_error(context, NativeTypeError, "Invalid BitmapData hit test operand", InvalidOperand);
    }
    const FVM_BitmapState *first = fvm_bitmap_pixels(&target);
    if (result != FVM_OK || !first || first->disposed)
    {
        return result;
    }
    box[0] -= origin[0];
    box[1] -= origin[1];
    return overlap(script.work, *first, threshold, box, 0, 0, out);
}
}

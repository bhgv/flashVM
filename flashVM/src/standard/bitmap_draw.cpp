/* Copyright (c) 2026 bhgv
 * EN: Snapshot BitmapData.draw sources, clip the destination and blend pixels.
 * RU: Снимать данные источника BitmapData.draw, обрезать и смешивать пиксели.
 */
#include "bitmap_draw.hpp"
#include "connection/net_video_access.hpp"
#include "../avm2/host_bindings.hpp"
#include "bitmap_state.hpp"
#include "../avm2/bitmap.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/standard.h"
#include <cmath>
#include <cstring>

namespace
{
using namespace fvm_geometry_detail;

#define FVM_BITMAP_DRAW_ALPHA 11U /* Use display source geometry as an alpha mask. */
#define FVM_BITMAP_DRAW_ERASE 12U /* Subtract display source alpha from destination alpha. */
const unsigned int VideoPolicyError = 2123; /* SecurityError for cross-domain pixel reads. */


/* Round a finite color component into one saturated byte. */
unsigned char byte(double value)
{
    return (unsigned char)(value <= 0 ? 0 : value >= 255 ? 255 : std::floor(value + .5));
}


/* Preserve ordinary ActionScript truth rules for smoothing flags. */
bool truth(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT || (value.type == FVM_VALUE_BOOLEAN && value.boolean) ||
           (value.type == FVM_VALUE_NUMBER && value.number && value.number == value.number) ||
           (value.type == FVM_VALUE_STRING && fvm_value_string_size(&value));
}


/* Read copied numeric public fields with an explicit arithmetic bound. */
FVM_Result
fields(FVM_Context *c, FVM_Object *object, const char *const *names, unsigned count, double *values, double bound)
{
    for (unsigned i = 0; i < count; ++i)
    {
        FVM_Value value;
        FVM_Result r = fvm_object_get(c, object, names[i], &value);
        if (r == FVM_OK)
        {
            r = fvm_value_to_number(c, &value, values + i);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (values[i] != values[i] || std::fabs(values[i]) > bound)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* Read an optional public tuple while preserving identity/default values for null/undefined. */
FVM_Result optional(FVM_Context *c,
                    unsigned n,
                    const FVM_Value *args,
                    unsigned index,
                    const char *const *names,
                    unsigned count,
                    double *values,
                    double bound)
{
    if (n <= index || args[index].type == FVM_VALUE_NULL || args[index].type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    FVM_Object *object = 0;
    FVM_Result r = object_argument(c, n, args, index, object);
    return r == FVM_OK ? fields(c, object, names, count, values, bound) : r;
}


/* EN: Match a counted string without running a user conversion.
 * RU: Сверить строку заданной длины без пользовательского преобразования. */
FVM_Result named_mode(const FVM_Value &name, unsigned &mode)
{
    const char *const names[] = {"normal",
                                 "layer",
                                 "multiply",
                                 "screen",
                                 "lighten",
                                 "darken",
                                 "difference",
                                 "add",
                                 "subtract",
                                 "invert",
                                 "alpha",
                                 "erase",
                                 "overlay",
                                 "hardlight"};
    for (unsigned i = 0; i < 14; ++i)
    {
        if (fvm_value_string_size(&name) == std::strlen(names[i]) &&
            !std::memcmp(name.string, names[i], std::strlen(names[i])))
        {
            mode = i + 1;
            return FVM_OK;
        }
    }
    return FVM_INVALID_ARGUMENT;
}


/* Resolve the fourteen documented integer/string blend modes without silently falling back. */
FVM_Result blend_mode(FVM_Context *c, unsigned n, const FVM_Value *args, unsigned &mode)
{
    mode = 1;
    if (n < 4 || args[3].type == FVM_VALUE_NULL || args[3].type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    if (args[3].type == FVM_VALUE_NUMBER)
    {
        if (args[3].number >= 1 && args[3].number <= 14 && args[3].number == std::floor(args[3].number))
        {
            mode = (unsigned)args[3].number;
            return FVM_OK;
        }
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value name;
    FVM_Result r = fvm_value_to_string(c, args + 3, &name);
    if (r != FVM_OK)
    {
        return r;
    }
    return named_mode(name,mode);
}


/* Evaluate one separable RGB blend operation before alpha compositing. */
double blend_channel(unsigned mode, double source, double dest)
{
    switch (mode)
    {
    case 3:
        return source * dest / 255;
    case 4:
        return 255 - (255 - source) * (255 - dest) / 255;
    case 5:
        return source > dest ? source : dest;
    case 6:
        return source < dest ? source : dest;
    case 7:
        return std::fabs(source - dest);
    case 8:
        return source + dest > 255 ? 255 : source + dest;
    case 9:
        return dest > source ? dest - source : 0;
    case 10:
        return 255 - dest;
    case 13:
        return dest < 128 ? 2 * source * dest / 255 : 255 - 2 * (255 - source) * (255 - dest) / 255;
    case 14:
        return source < 128 ? 2 * source * dest / 255 : 255 - 2 * (255 - source) * (255 - dest) / 255;
    default:
        return source;
    }
}


/* EN: Blend straight RGBA source into dest. coverage comes from source geometry.
 * avm2 applies Flash's premultiplied RGB round trip after an alpha edit.
 * RU: Смешать прямые RGBA source и dest. coverage задаётся геометрией источника.
 * avm2 учитывает округление RGB Flash после изменения альфы. */
void composite(unsigned mode, const unsigned char *source, unsigned char *dest, bool transparent,
               unsigned coverage, bool avm2)
{
    double sa = source[3] / 255.0, da = dest[3] / 255.0;
    if (mode == FVM_BITMAP_DRAW_ALPHA || mode == FVM_BITMAP_DRAW_ERASE)
    {
        if (!transparent || (mode == FVM_BITMAP_DRAW_ALPHA ? !coverage : !source[3]))
        {
            return;
        }
        double factor = mode == FVM_BITMAP_DRAW_ALPHA ? 1 - coverage / 255.0 + sa : 1 - sa;
        if (factor > 1)
        {
            factor = 1;
        }
        if (factor < 0)
        {
            factor = 0;
        }
        const unsigned char prior_alpha = dest[3];
        dest[3] = byte(prior_alpha * factor);
        if (!dest[3])
        {
            dest[0] = dest[1] = dest[2] = 0;
        }
        else if (avm2 && dest[3] != prior_alpha)
        {
            fvm_avm2::bitmap_flash_rgb(dest);
        }
        return;
    }
    if (!sa)
    {
        return;
    }
    double alpha = sa + da * (1 - sa);
    for (unsigned i = 0; i < 3; ++i)
    {
        double value =
            sa * (1 - da) * source[i] + (1 - sa) * da * dest[i] + sa * da * blend_channel(mode, source[i], dest[i]);
        dest[i] = alpha ? byte(value / alpha) : 0;
    }
    dest[3] = transparent ? byte(alpha * 255) : 255;
}


/* Own a temporary bitmap rectangle path through all C++ error exits. */
struct RectanglePath
{
    FVM_Path *value; /* Owned path, released after the bitmap sampler returns. */


    /* Start with no allocated geometry. */
    RectanglePath() : value(0)
    {
    }


    /* Release any adopted C raster path. */
    ~RectanglePath()
    {
        fvm_path_destroy(value);
    }

  private:

    /* Keep path ownership unique. */
    RectanglePath(const RectanglePath &);
    /* Disable shallow copies of native handles. */
    RectanglePath &operator=(const RectanglePath &);
};


/* Draw one bitmap's full local rectangle using the common non-repeating affine sampler. */
FVM_Result bitmap_source(FVM_BitmapState *source,
                         const FVM_BitmapPaint &options,
                         FVM_RasterSurface *destination,
                         FVM_RasterSurface *coverage)
{
    FVM_BitmapPaint paint = options;
    FVM_RasterSurface input = {source->pixels.begin(), source->width, source->height, (size_t)source->width * 4};
    paint.source = &input;
    RectanglePath path;
    FVM_Result r = fvm_path_create(&path.value);
    const double x[] = {0, (double)source->width, (double)source->width, 0, 0};
    const double y[] = {0, 0, (double)source->height, (double)source->height, 0};
    for (unsigned i = 0; r == FVM_OK && i < 5; ++i)
    {
        FVM_PathCommand command;
        std::memset(&command, 0, sizeof(command));
        command.verb = i == 4 ? FVM_PATH_CLOSE : i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        command.x[0] = x[i];
        command.y[0] = y[i];
        r = fvm_path_add(path.value, &command);
    }
    if (r == FVM_OK)
    {
        r = fvm_path_transform(path.value, &paint.matrix);
    }
    if (r == FVM_OK)
    {
        r = fvm_path_draw_bitmap(path.value, destination, &paint, 0);
    }
    if (r == FVM_OK && coverage)
    {
        FVM_RasterColor opaque = {255, 255, 255, 255};
        r = fvm_path_draw(path.value, coverage, opaque, 0, 0);
    }
    return r;
}


/* [GC:] EN: Render from rooted objects and plain fields. Native callers
 * publish only after staging succeeds and never throw a script exception.
 * RU: Рисовать по удерживаемым объектам и числам. Вызов из FRE публикует
 * только готовый снимок и не создаёт исключения скрипта. */
FVM_Result draw_prepared(FVM_Context *c, FVM_Object *self, FVM_Object *source,
    FVM_BitmapPaint &paint, const double *matrix, const double *color, unsigned mode,
    const double *clip, bool avm2, FVM_Object *caller, bool native)
{
    /* Getter side effects may dispose either resource; refresh storage before borrowing pixels. */
    FVM_BitmapState *target = fvm_bitmap_pixels(self);
    FVM_Result r = FVM_OK;
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(source);
    if (!target || target->disposed || (bitmap && bitmap->disposed))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!bitmap && source->resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (avm2 && bitmap && (mode == FVM_BITMAP_DRAW_ALPHA || mode == FVM_BITMAP_DRAW_ERASE))
    {
        return FVM_OK;
    }
    paint.matrix.xx = matrix[0];
    paint.matrix.yx = matrix[1];
    paint.matrix.xy = matrix[2];
    paint.matrix.yy = matrix[3];
    paint.matrix.x0 = matrix[4];
    paint.matrix.y0 = matrix[5];
    for (unsigned i = 0; i < 4; ++i)
    {
        paint.multiply[i] = color[i];
        paint.add[i] = color[i + 4];
    }
    if (clip[2] <= 0 || clip[3] <= 0 || std::fabs(matrix[0] * matrix[3] - matrix[1] * matrix[2]) < 1e-20)
    {
        return FVM_OK;
    }
    unsigned width = target->width, height = target->height;
    size_t bytes = (size_t)width * height * 4;
    unsigned long limit = c->runtime->config.memory_limit_bytes;
    const bool alpha_mask = mode == FVM_BITMAP_DRAW_ALPHA;
    if (limit && bytes > limit / (alpha_mask ? 4 : 3))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<unsigned char> staged(bytes), covered;
    if (alpha_mask)
    {
        covered.resize(bytes);
    }
    FVM_RasterSurface geometry = {covered.begin(), width, height, (size_t)width * 4};
    FVM_RasterSurface *coverage = alpha_mask ? &geometry : 0;
    FVM_RasterSurface surface = {staged.begin(), width, height, (size_t)width * 4};
    {
        FVM_VideoReadScope access(c, caller);
        r = bitmap ? (access.allows(*source) ? bitmap_source(bitmap, paint, &surface, coverage) : FVM_UNSUPPORTED)
                   : fvm_movieclip_render_bitmap(c, source, &surface, paint.matrix, paint.multiply, paint.add, coverage, avm2);
        if (access.denied())
        {
            r = avm2 && !native ? fvm_avm2::raise_error(c, fvm_avm2::NativeSecurityError,
                "BitmapData.draw cannot read this video source", VideoPolicyError) : FVM_UNSUPPORTED;
        }
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (target->disposed || target->width != width || target->height != height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (native && fvm_bitmap_publish_write(*self) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* No allocations or script callbacks occur after this point: publication cannot fail halfway.
     */
    for (unsigned y = 0; y < height; ++y)
    {
        for (unsigned x = 0; x < width; ++x)
        {
            if (x + .5 >= clip[0] && x + .5 < clip[0] + clip[2] && y + .5 >= clip[1] && y + .5 < clip[1] + clip[3])
            {
                size_t offset = ((size_t)y * width + x) * 4;
                composite(mode,
                          staged.begin() + offset,
                          target->pixels.begin() + offset,
                          target->transparent,
                          coverage ? covered[offset + 3] : 0,
                          avm2);
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Validate args and snapshot the source before committing pixels to self.
 * avm2 applies the Player 9 blend-source rules. c owns self and rooted args;
 * out receives undefined on success, and failed preparation leaves the pixels untouched.
 * RU: Проверить args и снять источник перед изменением пикселей self.
 * avm2 задаёт правила источника Player 9. c владеет self и удерживаемыми args.
 * При успехе out получает undefined, при ошибке подготовки пиксели сохраняются. */
FVM_Result draw_bitmap(FVM_Context *c, FVM_Object *self, unsigned n, const FVM_Value *args,
                      FVM_Value *out, bool avm2, FVM_Object *caller)
{
    /* [GC:] Guard every borrowed source/class/receiver while public getter coercion can run. */
    FVM_NativeCallGuard guard(c);
    fvm_value_undefined(out);
    FVM_BitmapState *target = fvm_bitmap_pixels(self);
    if (!target || target->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    FVM_Object *source = 0;
    FVM_Result r = object_argument(c, n, args, 0, source);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_BitmapPaint paint;
    r = fvm_bitmap_paint_init(&paint);
    if (r != FVM_OK)
    {
        return r;
    }
    paint.repeat = 0;
    paint.smoothing = n > 5 && truth(args[5]);
    const char *const matrix_names[] = {"a", "b", "c", "d", "tx", "ty"};
    double matrix[6] = {1, 0, 0, 1, 0, 0};
    r = optional(c, n, args, 1, matrix_names, 6, matrix, 1000000);
    const char *const color_names[] = {"redMultiplier",
                                       "greenMultiplier",
                                       "blueMultiplier",
                                       "alphaMultiplier",
                                       "redOffset",
                                       "greenOffset",
                                       "blueOffset",
                                       "alphaOffset"};
    double color[8] = {1, 1, 1, 1, 0, 0, 0, 0};
    if (r == FVM_OK)
    {
        r = optional(c, n, args, 2, color_names, 8, color, 65536);
    }
    unsigned mode = 1;
    if (r == FVM_OK)
    {
        r = blend_mode(c, n, args, mode);
    }
    const char *const rect_names[] = {"x", "y", "width", "height"};
    double clip[4] = {0, 0, (double)target->width, (double)target->height};
    if (r == FVM_OK)
    {
        r = optional(c, n, args, 4, rect_names, 4, clip, 2000000);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    return draw_prepared(c,self,source,paint,matrix,color,mode,clip,avm2,caller,false);
}
}


/* [GC:] EN: Execute the legacy BitmapData.draw callback with its borrowed args.
 * RU: Выполнить штатный вызов BitmapData.draw AVM1 с заимствованными args. */
FVM_Result fvm_bitmap_draw(FVM_Context *context, FVM_Object *target, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *)
{
    return draw_bitmap(context, target, count, args, out, false, 0);
}


/* EN/RU: See bitmap_draw.hpp. / См. bitmap_draw.hpp. */
FVM_Result fvm_bitmap_draw_avm2(FVM_Context *context, FVM_Object *target, unsigned count,
    const FVM_Value *args, FVM_Value *out, FVM_Object *caller)
{
    return draw_bitmap(context, target, count, args, out, true, caller);
}


/* [GC:] EN/RU: See bitmap_draw.hpp. / См. bitmap_draw.hpp. */
FVM_Result fvm_bitmap_draw_values(FVM_Object &target, FVM_Object &source,
    const double *matrix, const double *color, const FVM_Value *blend,
    const double *clip, bool smoothing)
{
    unsigned mode = 1;
    if (blend && (blend->type != FVM_VALUE_STRING || named_mode(*blend,mode) != FVM_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_BitmapPaint paint;
    const FVM_Result result = fvm_bitmap_paint_init(&paint);
    if (result != FVM_OK)
    {
        return result;
    }
    paint.repeat = 0;
    paint.smoothing = smoothing;
    return draw_prepared(target.owner,&target,&source,paint,matrix,color,mode,clip,true,0,true);
}

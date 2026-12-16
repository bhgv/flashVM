/* Copyright (c) 2026 bhgv
 * [GC:] EN: Route typed AS3 BitmapData, Point and Rectangle to their shared native implementations.
 * RU: Направлять вызовы BitmapData, Point и Rectangle AS3 в общую нативную реализацию.
 */
#include "bitmap.hpp"
#include "../standard/bitmap_draw.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "matrix.hpp"
#include "../core/numeric_words.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/color_transform_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/transform_constants.h"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const unsigned int BitmapError = 2015; /* Invalid/disposed bitmap data. */
const unsigned int NullArgument = 2007; /* A required geometry or bitmap parameter is null. */
const unsigned long White = 0xffffffffUL; /* Default ARGB BitmapData fill. */
const unsigned int ArgLimit = 8; /* Maximum formal arguments for a supported pixel operation. */
const size_t HitTestOperand = 2; /* The hit operand reports a method-specific error for null. */
const char PointFactory[] = "flash.geom.Point"; /* Registered native Point constructor and class receiver. */


/* EN: Describe a native method and the AS3 signature it accepts.
 * RU: Описать нативный метод и принимаемую им сигнатуру AS3. */
struct AssetMethod
{
    const char *name;     /* Exact method key in the native prototype. */
    Type receiver;        /* Owner-local type expected on the receiver. */
    unsigned int minimum; /* Number of required positional arguments. */
    unsigned int maximum; /* Declared arity reported to bound callers. */
    Type arguments[ArgLimit]; /* AS3 coercion per position. Unused fields are AnyType. */
    bool writes_pixels;   /* Request presentation after a successful pixel write. */
};

const AssetMethod Methods[] = {
    {"getPixel", BitmapDataType, 2, 2, {IntType, IntType}, false},
    {"getPixel32", BitmapDataType, 2, 2, {IntType, IntType}, false},
    {"getPixels", BitmapDataType, 1, 1, {RectangleType}, false},
    {"compare", BitmapDataType, 1, 1, {BitmapDataType}, false},
    {"hitTest", BitmapDataType, 3, 5, {PointType, UIntType, AnyType, PointType, UIntType}, false},
    {"setPixel", BitmapDataType, 3, 3, {IntType, IntType, UIntType}, true},
    {"setPixel32", BitmapDataType, 3, 3, {IntType, IntType, UIntType}, true},
    {"setPixels", BitmapDataType, 2, 2, {RectangleType, ByteArrayType}, true},
    {"fillRect", BitmapDataType, 2, 2, {RectangleType, UIntType}, true},
    {"colorTransform", BitmapDataType, 2, 2, {RectangleType, ColorTransformType}, true},
    {"copyPixels", BitmapDataType, 3, 6, {BitmapDataType, RectangleType, PointType, BitmapDataType, PointType, BooleanType}, true},
    {"copyChannel", BitmapDataType, 5, 5, {BitmapDataType, RectangleType, PointType, UIntType, UIntType}, true},
    {"scroll", BitmapDataType, 2, 2, {IntType, IntType}, true},
    {"floodFill", BitmapDataType, 3, 3, {IntType, IntType, UIntType}, true},
    {"getColorBoundsRect", BitmapDataType, 2, 3, {UIntType, UIntType, BooleanType}, false},
    {"threshold", BitmapDataType, 5, 8, {BitmapDataType, RectangleType, PointType, StringType, UIntType, UIntType, UIntType, BooleanType}, true},
    {"merge", BitmapDataType, 7, 7, {BitmapDataType, RectangleType, PointType, UIntType, UIntType, UIntType, UIntType}, true},
    {"paletteMap", BitmapDataType, 3, 7, {BitmapDataType, RectangleType, PointType, ArrayType, ArrayType, ArrayType, ArrayType}, true},
    {"noise", BitmapDataType, 1, 5, {IntType, UIntType, UIntType, UIntType, BooleanType}, true},
    {"pixelDissolve", BitmapDataType, 3, 6, {BitmapDataType, RectangleType, PointType, IntType, IntType, UIntType}, true},
    {"applyFilter", BitmapDataType, 4, 4, {BitmapDataType, RectangleType, PointType, BitmapFilterType}, true},
    {"generateFilterRect", BitmapDataType, 2, 2, {RectangleType, BitmapFilterType}, false},
    {"draw", BitmapDataType, 1, 6, {BitmapDrawableType, MatrixType, ObjectType, StringType, RectangleType, BooleanType}, true},
    {"clone", BitmapDataType, 0, 0, {AnyType}, false},
    {"dispose", BitmapDataType, 0, 0, {AnyType}, true},
    {"clone", PointType, 0, 0, {AnyType}, false},
    {"add", PointType, 1, 1, {PointType}, false},
    {"subtract", PointType, 1, 1, {PointType}, false},
    {"equals", PointType, 1, 1, {PointType}, false},
    {"normalize", PointType, 1, 1, {NumberType}, false},
    {"offset", PointType, 2, 2, {NumberType, NumberType}, false},
    {"toString", PointType, 0, 0, {AnyType}, false},
    {"clone", RectangleType, 0, 0, {AnyType}, false},
    {"contains", RectangleType, 2, 2, {NumberType, NumberType}, false},
    {"containsPoint", RectangleType, 1, 1, {PointType}, false},
    {"containsRect", RectangleType, 1, 1, {RectangleType}, false},
    {"equals", RectangleType, 1, 1, {RectangleType}, false},
    {"intersection", RectangleType, 1, 1, {RectangleType}, false},
    {"union", RectangleType, 1, 1, {RectangleType}, false},
    {"intersects", RectangleType, 1, 1, {RectangleType}, false},
    {"inflate", RectangleType, 2, 2, {NumberType, NumberType}, false},
    {"inflatePoint", RectangleType, 1, 1, {PointType}, false},
    {"offset", RectangleType, 2, 2, {NumberType, NumberType}, false},
    {"offsetPoint", RectangleType, 1, 1, {PointType}, false},
    {"isEmpty", RectangleType, 0, 0, {AnyType}, false},
    {"setEmpty", RectangleType, 0, 0, {AnyType}, false},
    {"toString", RectangleType, 0, 0, {AnyType}, false},
    {"concat", ColorTransformType, 1, 1, {ColorTransformType}, false},
    {"toString", ColorTransformType, 0, 0, {AnyType}, false}
}; /* Shared native methods with AS3 coercions at their boundary. */

const AssetMethod ClassMethods[] = {
    {"distance", PointType, 2, 2, {PointType, PointType}, false},
    {"interpolate", PointType, 3, 3, {PointType, PointType, NumberType}, false},
    {"polar", PointType, 2, 2, {NumberType, NumberType}, false}
}; /* Shared native geometry factory methods. */


/* EN: Match an allowed instance or class method by receiver type and exact counted name.
 * RU: Найти допустимый метод экземпляра или класса по типу и точному имени. */
const AssetMethod *find(Type type, const FVM_Value &name, bool class_side)
{
    const AssetMethod *table = class_side ? ClassMethods : Methods;
    const size_t count = class_side ? sizeof(ClassMethods) / sizeof(*ClassMethods) : sizeof(Methods) / sizeof(*Methods);
    for (size_t i = 0; i < count; ++i)
    {
        if (table[i].receiver == type && core_name(name, table[i].name))
        {
            return table + i;
        }
    }
    return 0;
}


/* EN: Map a readable scalar or Point-valued property to its stable native key.
 * RU: Сопоставить числовое свойство или поле Point с постоянным нативным ключом. */
const char *property(Type type, const FVM_Value &name, Type &field)
{
    const char *const points[] = {"x", "y", "length"};
    const char *const boxes[] = {"x", "y", "width", "height", "left", "right", "top", "bottom", "topLeft", "bottomRight", "size"};
    const char *const channels[] = {"redMultiplier", "greenMultiplier", "blueMultiplier", "alphaMultiplier",
        "redOffset", "greenOffset", "blueOffset", "alphaOffset", "color"};
    if (type == ColorTransformType)
    {
        for (size_t i = 0; i < sizeof(channels) / sizeof(*channels); ++i)
        {
            if (core_name(name, channels[i]))
            {
                field = i == FVM_TRANSFORM_COLOR_COMPONENT_COUNT ? UIntType : NumberType;
                return field == UIntType ? "rgb" : channels[i];
            }
        }
        return 0;
    }
    const char *const *keys = type == PointType ? points : boxes;
    const size_t count = type == PointType ? sizeof(points) / sizeof(*points) : sizeof(boxes) / sizeof(*boxes);
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(name, keys[i]))
        {
            field = type == RectangleType && i >= 8 ? PointType : NumberType;
            return keys[i];
        }
    }
    return 0;
}


/* EN: Check that the retained BitmapData still owns writable pixels.
 * RU: Проверить, что удерживаемый BitmapData всё ещё владеет пикселями. */
bool live_bitmap(FVM_Object *object)
{
    const FVM_BitmapState *pixels = fvm_bitmap_pixels(object);
    return pixels && !pixels->disposed;
}


/* [GC:] EN: Construct a known shared native asset from rooted args.
 * RU: Создать общий нативный ресурс по известному имени и удерживаемым args. */
FVM_Result construct_shared(FVM_Context *context, const char *name, unsigned int count, const FVM_Value *args,
                             FVM_Value &out)
{
    FVM_Object *result = 0;
    const FVM_Result status = fvm_construct(context, name, count, args, &result);
    if (status == FVM_OK)
    {
        out = object(result);
    }
    return status;
}
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
Type bitmap_value_type(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *object = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    if (!object || object->owner != context)
    {
        return AnyType;
    }
    if (fvm_bitmap_pixels(object))
    {
        return BitmapDataType;
    }
    if (object->resource_kind == FVM_RESOURCE_POINT)
    {
        return PointType;
    }
    if (object->resource_kind == FVM_RESOURCE_COLOR_TRANSFORM)
    {
        return ColorTransformType;
    }
    return object->resource_kind == FVM_RESOURCE_RECTANGLE ? RectangleType : AnyType;
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
size_t bitmap_arity(Type type, const FVM_Value &name, bool class_side)
{
    const AssetMethod *method = find(type, name, class_side);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result read_bitmap_value(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    const Type type = bitmap_value_type(context, receiver);
    if (type == BitmapDataType)
    {
        const FVM_BitmapState *pixels = fvm_bitmap_pixels(receiver.object);
        const bool width = core_name(name, "width");
        const bool height = core_name(name, "height");
        const bool transparent = core_name(name, "transparent");
        if (!width && !height && !transparent && !core_name(name, "rect"))
        {
            return FVM_NOT_FOUND;
        }
        if (pixels->disposed)
        {
            return raise_error(context, NativeArgumentError, "Invalid BitmapData", BitmapError);
        }
        if (width || height)
        {
            fvm_value_number(&out, width ? pixels->width : pixels->height);
            return FVM_OK;
        }
        if (transparent)
        {
            fvm_value_boolean(&out, pixels->transparent);
            return FVM_OK;
        }
        const FVM_Value fields[] = {number(0), number(0), number(pixels->width), number(pixels->height)};
        return construct_shared(context, "flash.geom.Rectangle", sizeof(fields) / sizeof(*fields), fields, out);
    }
    Type field;
    const char *key = type != AnyType ? property(type, name, field) : 0;
    if (!key)
    {
        return FVM_NOT_FOUND;
    }
    if (type == ColorTransformType && field == UIntType)
    {
        double values[FVM_TRANSFORM_COLOR_COMPONENT_COUNT];
        if (!fvm_color_transform_values(context, receiver.object, values))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const uint32_t red = static_cast<uint32_t>(fvm_numeric_word(values[4]));
        const uint32_t green = static_cast<uint32_t>(fvm_numeric_word(values[5]));
        const uint32_t blue = static_cast<uint32_t>(fvm_numeric_word(values[6]));
        fvm_value_number(&out, static_cast<double>((red << 16) | (green << 8) | blue));
        return FVM_OK;
    }
    return fvm_object_get(context, receiver.object, key, &out);
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result bitmap_matrix(FVM_Context *context, FVM_Value &matrix)
{
    if (matrix.type == FVM_VALUE_NULL || matrix.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    const FVM_Object *value = matrix_value(context, matrix);
    if (!value)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Affine m = matrix_snapshot(*value);
    const FVM_Value fields[] = {number(m.xx), number(m.yx), number(m.xy), number(m.yy), number(m.x0), number(m.y0)};
    return construct_shared(context, "flash.geom.Matrix", sizeof(fields) / sizeof(*fields), fields, matrix);
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t maximum = id == NativeColorTransform ? FVM_TRANSFORM_COLOR_COMPONENT_COUNT :
        id == NativePoint ? 2 : id == NativeBitmap ? 3 : 4;
    if (count > maximum || (id == NativeBitmapData && count < 2))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of asset arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(maximum);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < maximum; ++i)
    {
        values[i] = number(id == NativeColorTransform && i < 4 ? 1 : 0);
    }
    const Type pixels[] = {IntType, IntType, BooleanType, UIntType};
    const Type display[] = {BitmapDataType, StringType, BooleanType};
    if (id == NativeBitmapData)
    {
        fvm_value_boolean(&values[2], 1);
        values[3] = number(White);
    }
    if (id == NativeBitmap)
    {
        values[0] = object(0);
        fvm_value_string(&values[1], "auto");
        fvm_value_boolean(&values[2], 0);
    }
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const Type type = id == NativeBitmapData ? pixels[i] : id == NativeBitmap ? display[i] : NumberType;
        const FVM_Result result = frame_.coerce_operand(values[i], type, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (id == NativeBitmap)
    {
        return new_bitmap_display(frame_.script_, values.begin(), out);
    }
    if (id == NativeBitmapData && (values[0].number < 1 || values[0].number > FVM_BITMAP_MAX_EXTENT ||
                                  values[1].number < 1 || values[1].number > FVM_BITMAP_MAX_EXTENT))
    {
        return raise_error(context, NativeArgumentError, "Invalid BitmapData size", BitmapError);
    }
    const char *klass = id == NativeColorTransform ? "flash.geom.ColorTransform" :
        id == NativePoint ? PointFactory : id == NativeRectangle ? "flash.geom.Rectangle" : "flash.display.BitmapData";
    return construct_shared(context, klass, static_cast<unsigned int>(maximum), values.begin(), out);
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::method(FVM_Object &target, Type type, const FVM_Value &name, size_t count,
                                    const FVM_Value *args, FVM_Value &out, bool class_side)
{
    const AssetMethod *method = find(type, name, class_side);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = target.owner;
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of asset method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool hit_test = type == BitmapDataType && core_name(name, "hitTest");
    if (hit_test && !live_bitmap(&target))
    {
        fvm_value_boolean(&out, false);
        return FVM_OK;
    }
    const bool color_transform = type == BitmapDataType && core_name(name, "colorTransform");
    if (color_transform && !live_bitmap(&target))
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result result = frame_.coerce_operand(values[i], method->arguments[i], FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            if (result == FVM_ERROR && method->arguments[i] == PointType)
            {
                return raise_error(context, NativeTypeError, "Asset method argument must be a Point",
                                   FVM_AVM2_COERCION_ERROR);
            }
            return result;
        }
        if (i < method->minimum && values[i].type == FVM_VALUE_NULL && !(hit_test && i == HitTestOperand))
        {
            return raise_error(context, NativeTypeError, "Asset method argument cannot be null", NullArgument);
        }
        if (method->arguments[i] == BitmapDataType && values[i].type == FVM_VALUE_OBJECT &&
            !live_bitmap(values[i].object))
        {
            return raise_error(context, NativeArgumentError, "Invalid source BitmapData", BitmapError);
        }
    }
    if (type == BitmapDataType && !live_bitmap(&target))
    {
        if (core_name(name, "dispose"))
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        return raise_error(context, NativeArgumentError, "Invalid BitmapData", BitmapError);
    }
    if (type == BitmapDataType && core_name(name, "draw"))
    {
        const FVM_Result matrix = count > 1 ? bitmap_matrix(context, values[1]) : FVM_OK;
        if (matrix != FVM_OK)
        {
            return matrix;
        }
        const FVM_Result result = fvm_bitmap_draw_avm2(context, &target,
            static_cast<unsigned int>(count), values.begin(), &out);
        return result == FVM_OK ? fvm_stage_request_update(context) : result;
    }
    if (type == BitmapDataType && core_name(name, "fillRect"))
    {
        return bitmap_fill_rectangle(target, *values[0].object, static_cast<uint32_t>(values[1].number), out);
    }
    if (type == BitmapDataType && core_name(name, "getPixels"))
    {
        return bitmap_pixels_bytes(frame_.script_, target, *values[0].object, 0, out);
    }
    if (type == BitmapDataType && core_name(name, "setPixels"))
    {
        return bitmap_pixels_bytes(frame_.script_, target, *values[0].object, byte_array(context, values[1]), out);
    }
    if (type == BitmapDataType && core_name(name, "compare"))
    {
        return compare_bitmaps(frame_.script_, target, *values[0].object, out);
    }
    if (hit_test)
    {
        return bitmap_hit_test(frame_.script_, target, count, values.begin(), out);
    }
    if (color_transform)
    {
        return transform_bitmap_colors(frame_.script_, target, *values[0].object, *values[1].object, out);
    }
    if (type == BitmapDataType && core_name(name, "paletteMap"))
    {
        return palette_map(target, count, values.begin(), out);
    }
    if (type == BitmapDataType && core_name(name, "pixelDissolve"))
    {
        return dissolve_bitmap(target, count, values.begin(), out);
    }
    FVM_Object *receiver = &target;
    if (class_side)
    {
        const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator factory =
            context->constructors.find(PointFactory);
        if (factory == context->constructors.end() || !factory->second.root)
        {
            return FVM_NOT_FOUND;
        }
        receiver = factory->second.root;
    }
    const char *entry = type == RectangleType && core_name(name, "containsRect") ? "containsRectangle" : method->name;
    const FVM_Result result = fvm_object_call(context, receiver, entry, static_cast<unsigned int>(count),
        values.begin(), &out);
    if (result == FVM_OK && type == BitmapDataType && core_name(name, "getPixel32"))
    {
        return coerce(context, out, UIntType);
    }
    return result == FVM_OK && method->writes_pixels ? fvm_stage_request_update(context) : result;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::write(FVM_Object &target, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = target.owner;
    if (display_matches(&target, BitmapType) && bitmap_display_property(name))
    {
        const Type field = core_name(name, "bitmapData") ? BitmapDataType : core_name(name, "pixelSnapping") ?
            StringType : BooleanType;
        FVM_Value converted = value;
        const FVM_Result result = frame_.coerce_operand(converted, field, FVM_AVM2_NO_CLASS);
        return result == FVM_OK ? write_bitmap_display(target, name, converted) : result;
    }
    const Type type = bitmap_value_type(context, object(&target));
    if (type == BitmapDataType)
    {
        return core_name(name, "width") || core_name(name, "height") || core_name(name, "transparent") ||
            core_name(name, "rect") ? raise_error(context, NativeReferenceError, "BitmapData property is read-only",
                FVM_AVM2_READ_ONLY_ERROR) : FVM_NOT_FOUND;
    }
    Type field;
    const char *key = type != AnyType ? property(type, name, field) : 0;
    if (!key)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "length"))
    {
        return raise_error(context, NativeReferenceError, "Asset property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    const FVM_Result result = frame_.coerce_operand(converted, field, FVM_AVM2_NO_CLASS);
    return result == FVM_OK ? fvm_object_set(context, &target, key, &converted) : result;
}
}

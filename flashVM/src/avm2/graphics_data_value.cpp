/* Copyright (c) 2026 bhgv
 * [GC:] EN: Common storage and coercion for the simple SWF10 graphics-data records.
 * RU: Общее хранение и приведение для простых записей graphics-data SWF10.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "graphics_data_value.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/line_style_state.hpp"
#include "../standard/line_style_constants.h"
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Describe constructor argument order, public names and exact types.
 * RU: Описать порядок аргументов конструктора, открытые имена и точные типы. */
struct Field
{
    const char *name; /* EN: Public name. / RU: Открытое имя. */
    Type type;       /* EN: Coercion type. / RU: Тип приведения. */
};

const Field Triangle[] = {
    {"vertices", VectorNumberType}, {"indices", VectorIntType},
    {"uvtData", VectorNumberType}, {"culling", StringType}
};
const Field SolidFill[] = {{"color", UIntType}, {"alpha", NumberType}};
const Field BitmapFill[] = {
    {"bitmapData", BitmapDataType}, {"matrix", MatrixType},
    {"repeat", BooleanType}, {"smooth", BooleanType}
};
const Field GradientFill[] = {
    {"type", StringType}, {"colors", ArrayType}, {"alphas", ArrayType},
    {"ratios", ArrayType}, {"matrix", MatrixType}, {"spreadMethod", StringType},
    {"interpolationMethod", StringType}, {"focalPointRatio", NumberType}
};


const Field ShaderFill[] = {
    {"shader", ShaderType}, {"matrix", MatrixType}
}; /* EN: Public live references. / RU: Открытые живые ссылки. */


const Field Stroke[] = {
    {"thickness", NumberType}, {"pixelHinting", BooleanType},
    {"scaleMode", StringType}, {"caps", StringType}, {"joints", StringType},
    {"miterLimit", NumberType}, {"fill", IGraphicsFillType}
};


/* EN: Choose the field table; EndFill is a zero-field marker.
 * RU: Выбрать таблицу полей; EndFill — маркер без полей. */
const Field *fields(GlobalNative id, size_t &count)
{
    if (id == NativeGraphicsTrianglePath)
    {
        count = sizeof(Triangle) / sizeof(*Triangle);
        return Triangle;
    }
    if (id == NativeGraphicsSolidFill)
    {
        count = sizeof(SolidFill) / sizeof(*SolidFill);
        return SolidFill;
    }
    if (id == NativeGraphicsBitmapFill)
    {
        count = sizeof(BitmapFill) / sizeof(*BitmapFill);
        return BitmapFill;
    }
    if (id == NativeGraphicsGradientFill)
    {
        count = GradientFieldCount;
        return GradientFill;
    }
    if (id == NativeGraphicsShaderFill)
    {
        count = sizeof(ShaderFill) / sizeof(*ShaderFill);
        return ShaderFill;
    }
    if (id == NativeGraphicsStroke)
    {
        count = StrokeFieldCount;
        return Stroke;
    }
    count = 0;
    return 0;
}


size_t find_field(GlobalNative id, const FVM_Value &name)
{
    size_t count;
    const Field *table = fields(id, count);
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(name, table[i].name))
        {
            return i;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN: Validate the culling selector before publishing, using Graphics names.
 * RU: Проверить селектор culling до публикации по именам Graphics. */
FVM_Result validate(FVM_Context *context, GlobalNative id, size_t index, const FVM_Value &value)
{
    if (id == NativeGraphicsTrianglePath && index == 3 &&
        !core_name(value, "none") && !core_name(value, "positive") && !core_name(value, "negative"))
    {
        return raise_error(context, NativeArgumentError, "Invalid GraphicsTrianglePath culling", 2008);
    }
    if (id == NativeGraphicsGradientFill &&
        ((index == GradientKind && !core_name(value, "linear") && !core_name(value, "radial")) ||
         (index == GradientSpread && !core_name(value, "pad") && !core_name(value, "reflect") &&
            !core_name(value, "repeat")) ||
         (index == GradientInterpolation && !core_name(value, "rgb") && !core_name(value, "linearRGB"))))
    {
        return raise_error(context, NativeArgumentError, "Invalid GraphicsGradientFill selector", 2008);
    }
    if (id == NativeGraphicsStroke && index >= StrokeScale && index <= StrokeJoin)
    {
        FVM_LineStyle style;
        const unsigned int selector = FVM_LINE_STYLE_SCALE + static_cast<unsigned int>(index - StrokeScale);
        if (fvm_line_selector(selector, value, style) != FVM_OK)
        {
            return raise_error(context, NativeArgumentError, "Invalid GraphicsStroke selector", 2008);
        }
    }
    return FVM_OK;
}
}


bool graphics_data_property(GlobalNative id, const FVM_Value &name)
{
    return find_field(id, name) != FVM_AVM2_NO_METHOD;
}


FVM_Result read_graphics_data_field(FVM_Object &record, GlobalNative id,
    const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "constructor"))
    {
        out = load_slot(&record, LibraryFifth);
        return FVM_OK;
    }
    const size_t index = find_field(id, name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&record, graphics_data_slot(index));
    return FVM_OK;
}


/* [GC:] EN: Coerce the rooted value, validate it and publish exactly one field.
 * RU: Преобразовать удерживаемое значение, проверить и опубликовать одно поле. */
FVM_Result write_graphics_data_field(FVM_Object &record, GlobalNative id,
    const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = record.owner;
    if (core_name(name, "constructor"))
    {
        return raise_error(context, NativeReferenceError, "Read-only graphics data constructor", FVM_AVM2_READ_ONLY_ERROR);
    }
    size_t count;
    const Field *table = fields(id, count);
    const size_t index = find_field(id, name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return raise_error(context, NativeReferenceError, "Graphics data is sealed", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result result = coerce(context, values[0], table[index].type);
    if (result != FVM_OK)
    {
        return result == FVM_ERROR ? raise_error(context, NativeTypeError,
            "Incompatible graphics data field", FVM_AVM2_COERCION_ERROR) : result;
    }
    result = validate(context, id, index, values[0]);
    if (result == FVM_OK)
    {
        record.indexed[graphics_data_slot(index)] = values[0];
    }
    return result;
}


/* [GC:] EN: Coerce all input fields before allocating the published record.
 * RU: Преобразовать все поля ввода до выделения публикуемой записи. */
FVM_Result LibraryOperation::construct_graphics_data(const FVM_Value &klass, GlobalNative id,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    size_t field_count;
    const Field *table = fields(id, field_count);
    if (!graphics_data_record(id) || count > field_count)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of graphics data arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(field_count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < field_count; ++i)
    {
        if (i < count)
        {
            values[i] = args[i];
            const FVM_Result status = frame_.coerce_operand(values[i], table[i].type, FVM_AVM2_NO_CLASS);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else if (id == NativeGraphicsTrianglePath)
        {
            values[i] = object(0);
            if (i == 3)
            {
                fvm_value_string(&values[i], "none");
            }
        }
        else if (id == NativeGraphicsShaderFill)
        {
            values[i] = object(0);
        }
        else if (id == NativeGraphicsBitmapFill)
        {
            values[i] = object(0);
            if (i >= 2)
            {
                fvm_value_boolean(&values[i], i == 2);
            }
        }
        else if (id == NativeGraphicsGradientFill)
        {
            values[i] = object(0);
            if (i == GradientKind || i == GradientSpread || i == GradientInterpolation)
            {
                fvm_value_string(&values[i], i == GradientKind ? "linear" :
                    i == GradientSpread ? "pad" : "rgb");
            }
            else if (i == GradientFocal)
            {
                fvm_value_number(&values[i], 0);
            }
        }
        else if (id == NativeGraphicsStroke)
        {
            values[i] = object(0);
            if (i == StrokeThickness)
            {
                fvm_value_number(&values[i], std::numeric_limits<double>::quiet_NaN());
            }
            else if (i == StrokeHinting)
            {
                fvm_value_boolean(&values[i], false);
            }
            else if (i >= StrokeScale && i <= StrokeJoin)
            {
                fvm_value_string(&values[i], i == StrokeScale ? "normal" :
                    i == StrokeCap ? "none" : "round");
            }
            else if (i == StrokeMiter)
            {
                fvm_value_number(&values[i], 3);
            }
        }
        else
        {
            fvm_value_number(&values[i], i == 0 ? 0 : 1);
        }
        const FVM_Result status = validate(context, id, i, values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }

    /* EN: Original object references remain live GC-visible slots, never copied here.
     * RU: Исходные ссылки остаются живыми полями GC, здесь не копируются. */
    FVM_Value created;
    const FVM_Result result = new_library_value(context, id, created);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(context, created.object);
        for (size_t i = 0; i < field_count; ++i)
        {
            created.object->indexed[graphics_data_slot(i)] = values[i];
        }
        created.object->indexed[LibraryFifth] = klass;
        out = created;
    }
    return result;
}
}

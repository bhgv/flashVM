/* Copyright (c) 2026 bhgv
 * [GC:] EN: GraphicsPath uses live AVM2 vector edges and the shared C ABI append.
 * RU: GraphicsPath хранит живые ссылки AVM2 на векторы и использует общий C ABI.
 */
#include "activation.hpp"
#include "caller_api_level.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "graphics_path_value.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "flashvm/graphics_path.h"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Public method signatures; wide variants encode a padding pair.
 * RU: Сигнатуры открытых методов; wide-варианты кодируют пару-заполнитель. */
struct CommandMethod
{
    const char *name;  /* EN: AS3 method. / RU: Метод AS3. */
    long command;      /* EN: Shared selector. / RU: Общий селектор. */
    size_t count;      /* EN: Number of arguments. / RU: Число аргументов. */
    size_t padding;    /* EN: Ignored operands. / RU: Игнорируемые операнды. */
};

const CommandMethod Methods[] = {
    {"moveTo", FVM_GRAPHICS_PATH_MOVE_TO, 2, 0},
    {"lineTo", FVM_GRAPHICS_PATH_LINE_TO, 2, 0},
    {"curveTo", FVM_GRAPHICS_PATH_CURVE_TO, 4, 0},
    {"wideMoveTo", FVM_GRAPHICS_PATH_WIDE_MOVE_TO, 2, 2},
    {"wideLineTo", FVM_GRAPHICS_PATH_WIDE_LINE_TO, 2, 2},
    {"cubicCurveTo", FVM_GRAPHICS_PATH_CUBIC_CURVE_TO, 6, 0}
};

/* EN: The cubic command is FP11-only, including bound method lookup.
 * RU: Кубическая команда доступна с FP11, включая поиск связанного метода. */
const CommandMethod *find_method(const FVM_Value &name, FVM_Context *context)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (core_name(name, Methods[i].name))
        {
            return Methods[i].command != FVM_GRAPHICS_PATH_CUBIC_CURVE_TO || caller_fp11(context) ?
                Methods + i : 0;
        }
    }
    return 0;
}


/* EN: Private managed slots: commands, data, winding, class token.
 * RU: Закрытые управляемые поля: commands, data, winding, токен класса. */
unsigned long field_slot(const FVM_Value &name)
{
    if (core_name(name, "commands"))
    {
        return LibraryFirst;
    }
    if (core_name(name, "data"))
    {
        return LibrarySecond;
    }
    if (core_name(name, "winding"))
    {
        return LibraryThird;
    }
    return core_name(name, "constructor") ? LibraryFourth : LibraryId;
}


Type field_type(unsigned long slot)
{
    return slot == LibraryFirst ? VectorIntType : slot == LibrarySecond ? VectorNumberType : StringType;
}


/* EN: A winding setter accepts only exact supported values.
 * RU: Setter winding принимает только точные поддержанные значения. */
FVM_Result validate_winding(FVM_Context *context, const FVM_Value &value)
{
    return core_name(value, "evenOdd") || core_name(value, "nonZero") ? FVM_OK :
        raise_error(context, NativeArgumentError, "Invalid GraphicsPath winding", 2008);
}
}


bool graphics_path_property(const FVM_Value &name)
{
    const unsigned long slot = field_slot(name);
    return slot != LibraryId && slot != LibraryFourth;
}


size_t graphics_path_arity(const FVM_Value &name, FVM_Context *context)
{
    const CommandMethod *method = find_method(name, context);
    return method ? method->count : FVM_AVM2_NO_METHOD;
}


FVM_Result read_graphics_path_field(FVM_Object &path, const FVM_Value &name, FVM_Value &out)
{
    const unsigned long slot = field_slot(name);
    if (slot == LibraryId)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&path, slot);
    return FVM_OK;
}


FVM_Result write_graphics_path_field(FVM_Object &path, const FVM_Value &name, const FVM_Value &value)
{
    const unsigned long slot = field_slot(name);
    FVM_Context *context = path.owner;
    if (slot == LibraryFourth || find_method(name, context))
    {
        return raise_error(context, NativeReferenceError, "Read-only GraphicsPath member", FVM_AVM2_READ_ONLY_ERROR);
    }
    if (slot == LibraryId)
    {
        return raise_error(context, NativeReferenceError, "GraphicsPath is sealed", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result result = coerce(context, values[0], field_type(slot));
    if (result != FVM_OK)
    {
        return result == FVM_ERROR ? raise_error(context, NativeTypeError,
            "Invalid GraphicsPath field type", FVM_AVM2_COERCION_ERROR) : result;
    }
    if (slot == LibraryThird)
    {
        result = validate_winding(context, values[0]);
    }
    if (result == FVM_OK)
    {
        path.indexed[slot] = values[0];
    }
    return result;
}


/* [GC:] EN: Coerce every input before publication and keep the original vector identities.
 * RU: Преобразовать все параметры до публикации и сохранить идентичность векторов. */
FVM_Result LibraryOperation::construct_graphics_path(const FVM_Value &klass,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 3)
    {
        return raise_error(context, NativeArgumentError, "GraphicsPath expects at most three arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = object(0);
    values[1] = object(0);
    fvm_value_string(&values[2], "evenOdd");
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(values[i], field_type(LibraryFirst + i), FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Result result = validate_winding(context, values[2]);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value created;
    result = new_library_value(context, NativeGraphicsPath, created);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(context, created.object);
        created.object->indexed[LibraryFirst] = values[0];
        created.object->indexed[LibrarySecond] = values[1];
        created.object->indexed[LibraryThird] = values[2];
        created.object->indexed[LibraryFourth] = klass;
        out = created;
    }
    return result;
}


/* [GC:] EN: Coerce coordinates before taking the live vector snapshot. If either
 * vector is null, create it locally; publish the missing edge only after append.
 * RU: Преобразовать координаты до снимка живых векторов. Если вектор null,
 * создать его локально; опубликовать отсутствующую ссылку лишь после append. */
FVM_Result LibraryOperation::graphics_path_method(FVM_Object &path, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = path.owner;
    const CommandMethod *method = find_method(name, context);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    if (count != method->count)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of GraphicsPath arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    double coordinates[6] = {0, 0, 0, 0, 0, 0};
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value argument = args[i];
        const FVM_Result status = frame_.coerce_operand(argument, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        coordinates[method->padding + i] = argument.number;
    }
    const size_t total = count + method->padding;
    FVM_Result result = fvm_graphics_path_validate_command(method->command, coordinates, total,
        frame_.script_.movie.swf_version);
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT ? raise_error(context, NativeArgumentError,
            "Invalid GraphicsPath coordinates", 2004) : result;
    }
    fvm_detail::vector<FVM_Value> vectors(2);
    FVM_ValueVectorRootScope roots(context, vectors);
    vectors[0] = load_slot(&path, LibraryFirst);
    vectors[1] = load_slot(&path, LibrarySecond);
    for (size_t i = 0; i < 2; ++i)
    {
        if (vectors[i].type == FVM_VALUE_NULL)
        {
            result = new_vector(context, field_type(LibraryFirst + i), 0, false, vectors[i]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const VectorValue *vector = vector_value(context, vectors[i]);
        if (!vector || vector->fixed)
        {
            return raise_error(context, NativeRangeError, "Cannot change a fixed GraphicsPath vector",
                FVM_AVM2_VECTOR_FIXED_ERROR);
        }
    }
    result = fvm_graphics_path_vector_append(context, vectors[0].object, vectors[1].object,
        method->command, coordinates, total, frame_.script_.movie.swf_version);
    if (result == FVM_OK)
    {
        path.indexed[LibraryFirst] = vectors[0];
        path.indexed[LibrarySecond] = vectors[1];
        fvm_value_undefined(&out);
    }
    return result;
}
}

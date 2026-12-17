/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt Player 9 TextFormat values to the common text style storage.
 * RU: Приводить значения TextFormat Player 9 к общему хранилищу оформления текста.
 */
#include "text_field.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"
#include "flashvm/standard_text.h"
#include <cmath>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const size_t ConstructorFields = 13; /* Leading fields in the SDK constructor order. */
const unsigned int InvalidOption = 2008; /* Invalid format alignment. */
const unsigned int NullArgument = 2007; /* Required display value is null. */


/* EN: Describe a property conversion before publication to native style storage.
 * RU: Описать преобразование свойства перед записью в нативное хранилище стиля. */
struct FormatField
{
    const char *name; /* Public name used by the text style reader. */
    Type type;        /* Base AS3 conversion, before style-specific normalization. */
    bool rounded;     /* Whether this dimension rounds ties to the nearest even integer. */
};

const FormatField Fields[] = {
    {"font", StringType, false}, {"size", NumberType, true}, {"color", IntType, false},
    {"bold", BooleanType, false}, {"italic", BooleanType, false}, {"underline", BooleanType, false},
    {"url", StringType, false}, {"target", StringType, false}, {"align", StringType, false},
    {"leftMargin", NumberType, true}, {"rightMargin", NumberType, true}, {"indent", NumberType, true},
    {"leading", NumberType, true}, {"blockIndent", NumberType, true}, {"bullet", BooleanType, false},
    {"kerning", BooleanType, false}, {"letterSpacing", NumberType, false}, {"tabStops", ArrayType, false},
    {"display", StringType, false}
}; /* Names shared with the legacy TextFormat consumed by TextField. */


/* EN: Resolve a counted public property name, or return null.
 * RU: Сопоставить открытое имя с длиной либо вернуть null. */
const FormatField *format_field(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        if (load_name(name, Fields[i].name))
        {
            return Fields + i;
        }
    }
    return 0;
}


/* EN: Round a dimension as Player 9 does. Invalid signed-word results yield its minimum.
 * RU: Округлить размер по правилам Player 9. Результат вне знакового слова даёт его минимум. */
double dimension(double value)
{
    if (!(value >= FVM_INT32_MIN_NUMBER - 0.5 && value < FVM_INT32_MAX_NUMBER + 0.5))
    {
        return FVM_INT32_MIN_NUMBER;
    }
    const double low = std::floor(value);
    const double fraction = value - low;
    return fraction > 0.5 || (fraction == 0.5 && std::fmod(low, 2.0) != 0) ? low + 1 : low;
}


/* EN: Retrieve the Array's logical length without depending on its indexed slot density.
 * RU: Получить логическую длину Array независимо от заполненности индексов. */
FVM_Result tab_count(FVM_Object &array, unsigned long &out)
{
    FVM_Value length;
    const FVM_Result result = fvm_object_get(array.owner, &array, "length", &length);
    if (result != FVM_OK)
    {
        return result;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= 4294967295.0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = static_cast<unsigned long>(length.number);
    return FVM_OK;
}


/* [GC:] EN: Copy the stored stops into a fresh Array; changes to it cannot edit the format.
 * RU: Скопировать позиции в новый Array, изменение которого не меняет формат. */
FVM_Result read_stops(FVM_Object &source, FVM_Value &out)
{
    unsigned long count;
    FVM_Result result = tab_count(source, count);
    FVM_Object *copy = 0;
    if (result == FVM_OK)
    {
        result = fvm_array_create_like(source.owner, 0, count, &copy, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(source.owner, copy);
    FVM_ExecutionWorkScope work(source.owner);
    for (Slots::const_iterator slot = source.indexed.begin(); slot != source.indexed.end() && slot->first < count; ++slot)
    {
        result = work.step();
        if (result == FVM_OK)
        {
            result = fvm_array_store_own(source.owner, copy, slot->first, slot->second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = object(copy);
    return FVM_OK;
}
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result read_text_format(FVM_Object &format, const FVM_Value &name, FVM_Value &out)
{
    const FormatField *property = format_field(name);
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result result = field(&format, property->name, out);
    if (result != FVM_OK && load_name(name, "display"))
    {
        fvm_value_string(&out, "block");
        return FVM_OK;
    }
    return result == FVM_OK && property->type == ArrayType && out.type == FVM_VALUE_OBJECT ?
        read_stops(*out.object, out) : result;
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result TextOperation::construct_format(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > ConstructorFields)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of TextFormat arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Result result = fvm_standard_text_install(context);
    FVM_Object *format = 0;
    if (result == FVM_OK)
    {
        result = fvm_construct(context, "TextFormat", 0, 0, &format);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, format);
    format->properties["kerning"] = object(0);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value name;
        fvm_value_string(&name, Fields[i].name);
        result = write_format(*format, name, args[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = object(format);
    return FVM_OK;
}


/* [GC:] EN: Normalize a captured Array of stops before replacing the style's previous value.
 * RU: Нормировать удерживаемый Array позиций перед заменой предыдущего значения стиля. */
FVM_Result TextOperation::write_stops(FVM_Object &format, FVM_Object &source)
{
    unsigned long count;
    FVM_Result result = tab_count(source, count);
    FVM_Object *copy = 0;
    if (result == FVM_OK)
    {
        result = fvm_array_create_like(format.owner, 0, count, &copy, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(format.owner, copy);
    for (unsigned long i = 0; i < count; ++i)
    {
        result = frame_.script_.work.step();
        const Slots::const_iterator item = source.indexed.find(i);
        FVM_Value value = item == source.indexed.end() ? number(0) : item->second;
        if (result == FVM_OK)
        {
            result = frame_.coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        }
        if (result == FVM_OK)
        {
            result = fvm_array_store_own(format.owner, copy, i, number(dimension(value.number)));
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Value value = object(copy);
    return fvm_object_set(format.owner, &format, "tabStops", &value);
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result TextOperation::write_format(FVM_Object &format, const FVM_Value &name, FVM_Value value)
{
    const FormatField *property = format_field(name);
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    const bool display = load_name(name, "display");
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        if (display)
        {
            return raise_error(format.owner, NativeTypeError, "TextFormat.display must be non-null", NullArgument);
        }
        value = object(0);
        return fvm_object_set(format.owner, &format, property->name, &value);
    }
    const FVM_Result result = frame_.coerce_operand(value, property->type, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result == FVM_ERROR ?
            raise_error(format.owner, NativeTypeError, "Invalid TextFormat property type", FVM_AVM2_COERCION_ERROR) :
            result;
    }
    if (property->type == ArrayType)
    {
        return write_stops(format, *value.object);
    }
    if (load_name(name, "align") && !load_name(value, "left") && !load_name(value, "right") &&
        !load_name(value, "center") && !load_name(value, "justify"))
    {
        return raise_error(format.owner, NativeArgumentError, "Invalid TextFormat.align value", InvalidOption);
    }
    if (display && !load_name(value, "block") && !load_name(value, "inline") && !load_name(value, "none"))
    {
        value = object(0);
    }
    if (property->rounded)
    {
        value = number(dimension(value.number));
    }
    return fvm_object_set(format.owner, &format, property->name, &value);
}
}

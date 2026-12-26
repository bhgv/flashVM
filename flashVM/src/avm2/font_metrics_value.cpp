/* Copyright (c) 2026 bhgv
 * [GC:] EN: Materialize mutable, independent FontMetrics snapshots from real faces.
 * RU: Создавать изменяемые независимые снимки FontMetrics из реальных шрифтов.
 */
#include "font_metrics_value.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "element_format.hpp"
#include "font_description.hpp"
#include "font_lookup.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "flashvm/standard_text.h"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char *const Fields[] = { /* Constructor order / Порядок конструктора. */
    "emBox", "strikethroughOffset", "strikethroughThickness", "underlineOffset",
    "underlineThickness", "subscriptOffset", "subscriptScale", "superscriptOffset",
    "superscriptScale"
};
const size_t FieldCount = sizeof(Fields) / sizeof(*Fields); /* Nine SWF10 fields. / Девять полей SWF10. */


/* EN: Return field index or FieldCount for an unknown counted name.
 * RU: Вернуть номер поля или FieldCount для неизвестного имени с длиной. */
size_t field_index(const FVM_Value &name)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        if (core_name(name, Fields[i]))
        {
            return i;
        }
    }
    return FieldCount;
}


/* [GC:] EN: Publish a new record from rooted typed inputs and class.
 * RU: Опубликовать новую запись из удерживаемых типизированных полей и класса. */
FVM_Result publish_metrics(FVM_Context *context, const FVM_Value &klass,
    const FVM_Value *fields, FVM_Value &out)
{
    FVM_Value created;
    const FVM_Result result = new_library_value(context, NativeFontMetrics, created);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, created.object);
    for (size_t i = 0; i < FieldCount; ++i)
    {
        created.object->indexed[LibraryFirst + i] = fields[i];
    }
    created.object->indexed[LibraryFirst + FieldCount] = klass;
    out = created;
    return FVM_OK;
}


/* [GC:] EN: Read two fields of a rooted ElementFormat and four FontDescription
 * selectors. The description stays live through the format. No script calls.
 * RU: Прочитать два поля удерживаемого ElementFormat и четыре селектора
 * FontDescription. Описание удерживается через формат. Без вызовов скрипта. */
FVM_Result measure(Script &script, FVM_Object &record, FVM_FTEFontMetrics &metrics)
{
    FVM_Value key, font, size, family, weight, posture, lookup;
    fvm_value_string(&key, "fontDescription");
    FVM_Result result = read_element_format(record, key, font);
    if (result != FVM_OK || !library_instance(script.context, font, FontDescriptionType))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_string(&key, "fontSize");
    result = read_element_format(record, key, size);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_string(&key, "fontName");
    result = read_description(*font.object, key, family);
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontWeight");
        result = read_description(*font.object, key, weight);
    }
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontPosture");
        result = read_description(*font.object, key, posture);
    }
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontLookup");
        result = read_description(*font.object, key, lookup);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned int variant = (core_name(weight, "bold") ? FVM_TEXT_FONT_BOLD : 0U) |
        (core_name(posture, "italic") ? FVM_TEXT_FONT_ITALIC : 0U);
    return fvm_avm2_font_metrics(script.context, &script.movie, &family, variant,
        core_name(lookup, "embeddedCFF") ? 1 : 0, size.number, &metrics);
}


/* [GC:] EN: Build a fresh Rectangle and numeric values; root the rectangle before
 * creating the next managed object. A FontMetrics never retains the face or format.
 * RU: Создать новый Rectangle и числа; удержать Rectangle до следующего объекта.
 * FontMetrics не хранит ссылки на шрифт или формат. */
FVM_Result measured_fields(FVM_Context *context, const FVM_FTEFontMetrics &metrics,
    FVM_Value *fields)
{
    const double geometry[] = {0, metrics.em_y, metrics.em_size, metrics.em_size};
    FVM_Value args[4];
    for (size_t i = 0; i < 4; ++i)
    {
        fvm_value_number(args + i, geometry[i]);
    }
    FVM_Object *box = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", 4, args, &box);
    if (result != FVM_OK)
    {
        return result;
    }
    fields[0] = object(box);
    const double values[] = {metrics.strikethrough_offset, metrics.strikethrough_size,
        metrics.underline_offset, metrics.underline_size, metrics.subscript_offset,
        metrics.subscript_scale, metrics.superscript_offset, metrics.superscript_scale};
    for (size_t i = 1; i < FieldCount; ++i)
    {
        fvm_value_number(fields + i, values[i - 1]);
    }
    return FVM_OK;
}
}


/* EN/RU: Contract in font_metrics_value.hpp. / Контракт в font_metrics_value.hpp. */
bool font_metrics_property(const FVM_Value &name)
{
    return field_index(name) != FieldCount;
}


/* EN/RU: Contract in font_metrics_value.hpp. / Контракт в font_metrics_value.hpp. */
FVM_Result read_font_metrics(FVM_Object &record, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = field_index(name);
    if (index == FieldCount && !core_name(name, "constructor"))
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&record, LibraryFirst + index);
    return FVM_OK;
}


/* EN/RU: Contract in font_metrics_value.hpp. / Контракт в font_metrics_value.hpp. */
FVM_Result write_font_metrics(FVM_Object &record, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = record.owner;
    const size_t index = field_index(name);
    if (index == FieldCount)
    {
        return raise_error(context, NativeReferenceError, "Sealed FontMetrics",
            core_name(name, "constructor") ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> fields(1);
    FVM_ValueVectorRootScope roots(context, fields);
    fields[0] = value;
    const FVM_Result result = coerce(context, fields[0], index == 0 ? RectangleType : NumberType);
    if (result == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Incompatible FontMetrics field",
            FVM_AVM2_COERCION_ERROR);
    }
    if (result == FVM_OK)
    {
        record.indexed[LibraryFirst + index] = fields[0];
    }
    return result;
}


/* [GC:] EN: Validate all nine inputs with typed argument coercion before publication.
 * RU: Проверить девять аргументов с приведением типов до публикации. */
FVM_Result LibraryOperation::construct_font_metrics(const FVM_Value &klass, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count != FieldCount)
    {
        return raise_error(context, NativeArgumentError, "Expected nine FontMetrics arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> fields(FieldCount);
    FVM_ValueVectorRootScope roots(context, fields);
    for (size_t i = 0; i < FieldCount; ++i)
    {
        fields[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(fields[i],
            i == 0 ? RectangleType : NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return publish_metrics(context, klass, fields.begin(), out);
}


/* [GC:] EN: Query the exact face in the calling movie, then publish a fresh
 * snapshot. Missing faces or disabled native font support are catchable errors.
 * RU: Измерить точный шрифт в фильме вызывающего, выдать новый снимок.
 * Отсутствие шрифта или выключенный FONTS — перехватываемые ошибки. */
FVM_Result LibraryOperation::get_font_metrics(FVM_Object &record, size_t count, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (count)
    {
        return raise_error(script.context, NativeArgumentError, "getFontMetrics takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_FTEFontMetrics metrics;
    FVM_Result result = measure(script, record, metrics);
    if (result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED)
    {
        return raise_error(script.context, NativeError, "Font metrics unavailable", 0);
    }
    if (result == FVM_INVALID_ARGUMENT)
    {
        return raise_error(script.context, NativeArgumentError, "Invalid font metrics request", 2004);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> fields(FieldCount);
    FVM_ValueVectorRootScope roots(script.context, fields);
    result = measured_fields(script.context, metrics, fields.begin());
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value klass;
    result = script.read_class(NativeFontMetrics, klass);
    return result == FVM_OK ? publish_metrics(script.context, klass, fields.begin(), out) : result;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: SWF 10 FontDescription. The caller roots constructor arguments and
 * the receiver. Keep converted strings alive until all selectors are valid.
 * RU: FontDescription SWF 10. Вызывающий удерживает аргументы и получателя.
 * Сохранять преобразованные строки до завершения проверки всех параметров.
 */
#include "font_description.hpp"
#include "font_lookup.h"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "display_options.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/standard_text.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

/* EN: Keep the six constructor inputs in SDK order, separate from the lock.
 * RU: Шесть параметров конструктора идут в порядке SDK, блокировка отдельно. */
enum RequestField
{
    Family, Weight, Posture, Lookup, Rendering, Hinting, Locked, Constructor
};

struct RequestOption
{
    const char *name;      /* Public field / Открытое поле. */
    const char *initial;   /* Omitted argument / Пропущенный аргумент. */
    GlobalNative selector; /* Allowed constants / Разрешённые константы. */
};

const RequestOption Options[] = {
    {"fontName", "_serif", NoNative},
    {"fontWeight", "normal", NativeFontWeight},
    {"fontPosture", "normal", NativeFontPosture},
    {"fontLookup", "device", NativeFontLookup},
    {"renderingMode", "cff", NativeRenderingMode},
    {"cffHinting", "horizontalStem", NativeCFFHinting}
};


/* EN: Constructor is outside the writable range and doubles as the end marker.
 * RU: Ссылка на конструктор идёт за изменяемыми полями и служит границей. */
size_t request_field(const FVM_Value &name)
{
    for (size_t i = 0; i < Locked; ++i)
    {
        if (core_name(name, Options[i].name))
        {
            return i;
        }
    }
    return core_name(name, "locked") ? Locked : Constructor;
}


/* EN: Validate after string conversion. Match the same literals as static reads.
 * RU: Проверить уже приведённую строку по таблице статических констант. */
FVM_Result validate_request(FVM_Context *context, size_t index, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_STRING)
    {
        return raise_error(context, NativeTypeError, "Null FontDescription field", FVM_FTE_NULL_FIELD);
    }
    if (index != Family && !text_engine_option_value(Options[index].selector, value))
    {
        return raise_error(context, NativeArgumentError, "Invalid FontDescription selector", FVM_FTE_INVALID_OPTION);
    }
    return FVM_OK;
}


/* [GC:] EN: Store the class and all six strings on the managed record. A clone
 * starts unlocked even when the source has been locked.
 * RU: Хранить класс и шесть строк в управляемой записи. Копия доступна для
 * изменения даже после блокировки исходного объекта. */
FVM_Result publish_request(FVM_Context *context, const FVM_Value &klass,
    const FVM_Value *fields, FVM_Value &out)
{
    FVM_Value created;
    const FVM_Result result = new_library_value(context, NativeFontDescription, created);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, created.object);
    for (size_t i = 0; i < Locked; ++i)
    {
        created.object->indexed[LibraryFirst + i] = fields[i];
    }
    FVM_Value unlocked;
    fvm_value_boolean(&unlocked, false);
    created.object->indexed[LibraryFirst + Locked] = unlocked;
    created.object->indexed[LibraryFirst + Constructor] = klass;
    out = created;
    return FVM_OK;
}
}


/* EN/RU: See font_description.hpp. / См. font_description.hpp. */
bool description_property(const FVM_Value &name)
{
    return request_field(name) != Constructor;
}


FVM_Result read_description(FVM_Object &record, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = request_field(name);
    if (index == Constructor && !core_name(name, "constructor"))
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&record, LibraryFirst + index);
    return FVM_OK;
}


/* [GC:] EN: A rejected write leaves the old value intact, including the lock.
 * RU: При отказе прежние значения, включая блокировку, остаются неизменными. */
FVM_Result write_description(FVM_Object &record, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = record.owner;
    const size_t index = request_field(name);
    if (index == Constructor)
    {
        return raise_error(context, NativeReferenceError, "Sealed FontDescription",
            core_name(name, "constructor") ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (load_slot(&record, LibraryFirst + Locked).boolean)
    {
        return raise_error(context, NativeError, "FontDescription is locked", 0);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result result = coerce(context, values[0], index == Locked ? BooleanType : StringType);
    if (result == FVM_OK && index != Locked)
    {
        result = validate_request(context, index, values[0]);
    }
    if (result == FVM_OK)
    {
        record.indexed[LibraryFirst + index] = values[0];
    }
    return result;
}


/* EN/RU: See font_description.hpp. / См. font_description.hpp. */
void lock_description(FVM_Object &record)
{
    FVM_Value locked;
    fvm_value_boolean(&locked, true);
    record.indexed[LibraryFirst + Locked] = locked;
}


/* [GC:] EN: The caller keeps the source record live through allocation.
 * RU: Вызывающий удерживает исходную запись во время выделения памяти. */
FVM_Result clone_description(FVM_Object &record, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(record.owner, NativeArgumentError, "clone takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value fields[Locked];
    for (size_t i = 0; i < Locked; ++i)
    {
        fields[i] = load_slot(&record, LibraryFirst + i);
    }
    return publish_request(record.owner, load_slot(&record, LibraryFirst + Constructor), fields, out);
}


/* [GC:] EN: Fill defaults only for omitted values. An explicit null is checked.
 * RU: Подставлять значения только для пропущенных аргументов. Явный null проверяется. */
FVM_Result LibraryOperation::construct_description(const FVM_Value &klass, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > Locked)
    {
        return raise_error(context, NativeArgumentError, "Too many FontDescription arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(Locked);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < Locked; ++i)
    {
        if (i >= count)
        {
            fvm_value_string(&values[i], Options[i].initial);
            continue;
        }
        values[i] = args[i];
        FVM_Result result = frame_.coerce_operand(values[i], StringType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = validate_request(context, i, values[i]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return publish_request(context, klass, values.begin(), out);
}


/* [GC:] EN: Resolve exactly one style in the active dictionary and registry.
 * RU: Найти точное начертание в активном словаре и реестре. */
FVM_Result LibraryOperation::compatible_description(size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (count != DescriptionStyleCount)
    {
        return raise_error(script.context, NativeArgumentError, "Expected family, weight and posture",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(script.context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        FVM_Result result = frame_.coerce_operand(values[i], StringType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = validate_request(script.context, i, values[i]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const unsigned int variant = (core_name(values[Weight], "bold") ? FVM_TEXT_FONT_BOLD : 0U) |
        (core_name(values[Posture], "italic") ? FVM_TEXT_FONT_ITALIC : 0U);
    int found = 0;
    const FVM_Result result = fvm_avm2_cff_compatible(script.context, &script.movie, &values[Family],
        variant, &found);
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, found);
    }
    return result;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: SWF 10 paragraph configuration shared by interpreter and JIT.
 * RU: Конфигурация абзаца SWF 10, общая для интерпретатора и JIT.
 */
#include "fte_line_display.hpp"
#include "fte_config.hpp"
#include "fte_boundary.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "display_options.hpp"
#include "font_description.hpp"
#include "font_lookup.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Field descriptors in constructor order; then non-constructor fields.
 * RU: Описания полей в порядке конструктора; затем остальные поля. */
struct Field
{
    const char *name;       /* AS property / Свойство AS. */
    Type type;              /* Operand type / Тип операнда. */
    GlobalNative selector;  /* Enum, if any / Перечисление, если есть. */
    const char *initial;    /* String default / Строка по умолчанию. */
    double numeric;         /* Numeric default / Число по умолчанию. */
};

const Field Tab[] = {
    {"alignment", StringType, NativeTabAlignment, "start", 0},
    {"position", NumberType, NoNative, 0, 0},
    {"decimalAlignmentToken", StringType, NoNative, "", 0}
};
const Field Space[] = {
    {"locale", StringType, NoNative, "en", 0},
    {"lineJustification", StringType, NativeLineJustification, "unjustified", 0},
    {"letterSpacing", BooleanType, NoNative, 0, 0}
};
const Field East[] = {
    {"locale", StringType, NoNative, "ja", 0},
    {"lineJustification", StringType, NativeLineJustification, "allButLast", 0},
    {"justificationStyle", StringType, NativeJustificationStyle, "pushInKinsoku", 0}
};
const Field BlockFields[] = {
    {"content", ContentElementType, NoNative, 0, 0},
    {"tabStops", VectorTabStopType, NoNative, 0, 0},
    {"textJustifier", TextJustifierType, NoNative, 0, 0},
    {"lineRotation", StringType, NativeTextRotation, "rotate0", 0},
    {"baselineZero", StringType, NativeTextBaseline, "roman", 0},
    {"bidiLevel", IntType, NoNative, 0, 0},
    {"applyNonLinearFontScaling", BooleanType, NoNative, 0, 1},
    {"baselineFontDescription", FontDescriptionType, NoNative, 0, 0},
    {"baselineFontSize", NumberType, NoNative, 0, 12},
    {"userData", AnyType, NoNative, 0, 0},
    {"firstLine", ObjectType, NoNative, 0, 0},
    {"lastLine", ObjectType, NoNative, 0, 0},
    {"firstInvalidLine", ObjectType, NoNative, 0, 0},
    {"textLineCreationResult", StringType, NoNative, 0, 0}
};


/* EN: Borrow one immutable table; count also denotes constructor identity slot.
 * RU: Заимствовать постоянную таблицу; count также определяет поле класса. */
const Field *fields(GlobalNative id, size_t &count)
{
    count = 3;
    switch (id)
    {
    case NativeTabStop: return Tab;
    case NativeSpaceJustifier: return Space;
    case NativeEastAsianJustifier: return East;
    case NativeTextBlock: count = BlockConstructor; return BlockFields;
    default: count = 0; return 0;
    }
}


/* EN: Find a declared field without reading the instance.
 * RU: Найти объявленное поле без чтения экземпляра. */
size_t field_index(const Field *list, size_t count, const FVM_Value &name)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(name, list[i].name))
        {
            return i;
        }
    }
    return count;
}


/* EN: Immutable defaults for the native records.
 * RU: Неизменяемые исходные значения нативных записей. */
void initial(const Field &field, FVM_Value &value)
{
    if (field.initial)
    {
        fvm_value_string(&value, field.initial);
    }
    else if (field.type == NumberType || field.type == IntType)
    {
        fvm_value_number(&value, field.numeric);
    }
    else if (field.type == BooleanType)
    {
        fvm_value_boolean(&value, field.numeric != 0);
    }
    else
    {
        value = object(0);
    }
}


/* EN: Locale validation counts UTF-16, not UTF-8 bytes.
 * RU: Проверка локали считает единицы UTF-16, а не байты UTF-8. */
bool valid_locale(const FVM_Value &value)
{
    size_t units = 0;
    return value.type == FVM_VALUE_STRING &&
        fvm_value_get_utf16(&value, 0, 0, &units) == FVM_OK && units >= 2;
}


/* EN: Select East Asian default by primary locale subtag (case insensitive).
 * RU: Выбрать восточноазиатский вариант по первичному тегу локали (без регистра). */
bool east_locale(const FVM_Value &value)
{
    const size_t size = fvm_value_string_size(&value);
    const char *s = value.string;
    if (size < 2 || (size > 2 && s[2] != '-' && s[2] != '_'))
    {
        return false;
    }
    const char a = s[0] >= 'A' && s[0] <= 'Z' ? s[0] + ('a' - 'A') : s[0];
    const char b = s[1] >= 'A' && s[1] <= 'Z' ? s[1] + ('a' - 'A') : s[1];
    return (a == 'j' && b == 'a') || (a == 'z' && b == 'h') || (a == 'k' && b == 'o');
}


/* EN: Validate after coercion, before copying or changing ownership.
 * RU: Проверить после приведения, до копирования или изменения владения. */
FVM_Result validate(FVM_Context *context, GlobalNative id, size_t slot,
    const Field &field, const FVM_Value &value)
{
    if ((field.selector != NoNative && (value.type != FVM_VALUE_STRING ||
        !text_engine_option_value(field.selector, value))) ||
        (id == NativeTextBlock && slot == BlockRotation && core_name(value, "auto")) ||
        (id == NativeTextBlock && slot == BlockBaseline && core_name(value, "useDominantBaseline")))
    {
        return raise_error(context, NativeArgumentError, "Invalid FTE option", FVM_FTE_INVALID_OPTION);
    }
    if ((id == NativeTabStop && slot == 1) ||
        (id == NativeTextBlock && (slot == BlockBidi || slot == BlockSize)))
    {
        if (!(value.number >= 0))
        {
            return raise_error(context, NativeArgumentError, "Invalid FTE numeric field", 2004);
        }
    }
    if (fte_justifier_class(id) && slot == 0 && !valid_locale(value))
    {
        return raise_error(context, NativeArgumentError, "Invalid locale", FVM_FTE_INVALID_OPTION);
    }
    return FVM_OK;
}


/* [GC:] EN: Stage isolated configuration before publication. Retain the
 * baseline font separately; line shaping will consume it in the next stage.
 * RU: Подготовить изолированную конфигурацию до публикации. Отдельно удержать
 * базовый шрифт; на следующем этапе его использует компоновщик строк. */
FVM_Result prepare(FVM_Context *context, GlobalNative id, size_t slot, FVM_Value &value)
{
    FVM_Value copy;
    FVM_Result result = FVM_OK;
    if (id == NativeTextBlock && slot == BlockTabs)
    {
        result = copy_fte_tabs(context, value, copy);
    }
    else if (id == NativeTextBlock && slot == BlockJustifier)
    {
        if (!fte_justifier_class(library_value_id(context, value)))
        {
            return raise_error(context, NativeArgumentError, "Invalid TextJustifier", FVM_FTE_INVALID_OPTION);
        }
        result = clone_fte_config(*value.object, copy);
    }
    else
    {
        return FVM_OK;
    }
    if (result == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid tab positions", FVM_FTE_INVALID_OPTION);
    }
    if (result == FVM_OK)
    {
        value = copy;
    }
    return result;
}


/* [GC:] EN: Commit checked root edge or a prepared field.
 * RU: Опубликовать проверенную корневую ссылку или подготовленное поле. */
FVM_Result publish(FVM_Object &record, GlobalNative id, size_t slot, const FVM_Value &value)
{
    if (id == NativeTextBlock && slot == BlockContent)
    {
        const FVM_Result result = fvm_fte_block_content(record.owner, &record, &value);
        return result == FVM_INVALID_ARGUMENT ? raise_error(record.owner, NativeArgumentError,
            "Content already attached or invalid", FVM_FTE_INVALID_OPTION) : result;
    }
    record.indexed[LibraryFirst + slot] = value;
    if (id == NativeTextBlock && slot != BlockUserData)
    {
        invalidate_fte_block(&record);
    }
    return FVM_OK;
}
}


/* EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
bool fte_config_class(GlobalNative id)
{
    return id >= NativeTabStop && id <= NativeTextBlock;
}


/* EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
bool fte_justifier_class(GlobalNative id)
{
    return id == NativeSpaceJustifier || id == NativeEastAsianJustifier;
}


/* EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
bool fte_config_property(GlobalNative id, const FVM_Value &name)
{
    size_t count = 0;
    const Field *list = fields(id, count);
    return field_index(list, count, name) < count;
}


/* EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
size_t fte_config_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeTextBlock)
    {
        if (core_name(name, "createTextLine"))
        {
            return 4;
        }
        if (core_name(name, "releaseLines"))
        {
            return 2;
        }
        FVM_FTEBoundaryKind boundary;
        if (core_name(name, "getTextLineAtCharIndex") || fte_boundary_method(name, boundary))
        {
            return 1;
        }
        if (core_name(name, "releaseLineCreationData"))
        {
            return 0;
        }
    }
    return fte_justifier_class(id) && core_name(name, "clone") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
FVM_Result clone_fte_config(FVM_Object &record, FVM_Value &out)
{
    const GlobalNative id = library_value_id(record.owner, object(&record));
    if (id != NativeTabStop && !fte_justifier_class(id))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value copy;
    const FVM_Result result = new_library_value(record.owner, id, copy);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(record.owner, copy.object);
    for (size_t i = 0; i <= 3; ++i)
    {
        copy.object->indexed[LibraryFirst + i] = load_slot(&record, LibraryFirst + i);
    }
    out = copy;
    return FVM_OK;
}


/* [GC:] EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
FVM_Result read_fte_config(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    size_t count = 0;
    const Field *list = fields(id, count);
    const size_t slot = field_index(list, count, name);
    if (slot == count && !core_name(name, "constructor"))
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value value = load_slot(&record, LibraryFirst + slot);
    if (id == NativeTextBlock && slot == BlockTabs)
    {
        return copy_fte_tabs(record.owner, value, out);
    }
    if (id == NativeTextBlock && slot == BlockJustifier)
    {
        return clone_fte_config(*value.object, out);
    }
    out = value;
    return FVM_OK;
}


/* [GC:] EN/RU: See fte_config.hpp. / См. fte_config.hpp. */
FVM_Result write_fte_config(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = record.owner;
    size_t count = 0;
    const Field *list = fields(id, count);
    const size_t slot = field_index(list, count, name);
    const bool fixed = slot < count || core_name(name, "constructor") ||
        fte_config_arity(id, name) != FVM_AVM2_NO_METHOD;
    if (slot == count || (id == NativeTextBlock && slot >= BlockFirstLine) ||
        (fte_justifier_class(id) && slot == 0))
    {
        return raise_error(context, NativeReferenceError, "Cannot write FTE member",
            fixed ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result status = coerce(context, values[0], list[slot].type);
    if (status == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Incompatible FTE field", FVM_AVM2_COERCION_ERROR);
    }
    if (status == FVM_OK)
    {
        status = validate(context, id, slot, list[slot], values[0]);
    }
    if (status == FVM_OK)
    {
        status = prepare(context, id, slot, values[0]);
    }
    return status == FVM_OK ? publish(record, id, slot, values[0]) : status;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::construct_fte_config(const FVM_Value &klass, GlobalNative id,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeTextJustifier)
    {
        return raise_error(context, NativeArgumentError, "TextJustifier is abstract", FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
    }
    size_t slots = 0;
    const Field *list = fields(id, slots);
    if (count > (id == NativeTextBlock ? static_cast<size_t>(BlockUserData) : slots))
    {
        return raise_error(context, NativeArgumentError, "Too many FTE arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(slots);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < slots; ++i)
    {
        initial(list[i], values[i]);
        if (i < count)
        {
            values[i] = args[i];
            FVM_Result status = frame_.coerce_operand(values[i], list[i].type, FVM_AVM2_NO_CLASS);
            if (status == FVM_ERROR)
            {
                return raise_error(context, NativeTypeError, "Incompatible FTE argument", FVM_AVM2_COERCION_ERROR);
            }
            if (status == FVM_OK)
            {
                status = validate(context, id, i, list[i], values[i]);
            }
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (id == NativeTextBlock && i == BlockJustifier && values[i].type == FVM_VALUE_NULL)
        {
            FVM_Value locale;
            fvm_value_string(&locale, "en");
            FVM_Result status = fte_justifier_for_locale(1, &locale, values[i]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            const FVM_Result status = prepare(context, id, i, values[i]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    FVM_Value created;
    FVM_Result status = new_library_value(context, id, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    for (size_t i = 0; i < slots; ++i)
    {
        created.object->indexed[LibraryFirst + i] =
            id == NativeTextBlock && i == BlockContent ? object(0) : values[i];
    }
    created.object->indexed[LibraryFirst + slots] = klass;
    if (id == NativeTextBlock)
    {
        status = publish(*created.object, id, BlockContent, values[BlockContent]);
    }
    if (status == FVM_OK)
    {
        out = created;
    }
    return status;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::fte_justifier_for_locale(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "Expected one locale", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = args[0];
    FVM_Result status = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!valid_locale(values[0]))
    {
        return raise_error(context, NativeArgumentError, "Invalid locale", FVM_FTE_INVALID_OPTION);
    }
    const GlobalNative id = east_locale(values[0]) ? NativeEastAsianJustifier : NativeSpaceJustifier;
    status = frame_.script_.read_class(id, values[1]);
    return status == FVM_OK ? construct_fte_config(values[1], id, 1, values.begin(), out) : status;
}
}

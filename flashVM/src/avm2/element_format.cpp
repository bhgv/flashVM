/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed style records shared by AVM2 interpretation and native JIT.
 * The caller roots receivers and arguments. Only checked managed values reach
 * the record; font descriptions and class identities remain visible to GC.
 * RU: Управляемые стили, общие для интерпретатора AVM2 и нативного JIT.
 * Вызывающий удерживает получателей и аргументы. В запись попадают только
 * проверенные значения; описания шрифтов и классы видны сборщику мусора.
 */
#include "element_format.hpp"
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


/* EN: Public constructor order followed by the lock and class reference.
 * RU: Порядок открытого конструктора, затем блокировка и ссылка на класс. */
enum FormatField
{
    Font, Size, Color, Alpha, Rotation, Dominant, Alignment, Shift, Kerning,
    Right, Left, Locale, Break, DigitCase, DigitWidth, Ligatures, Typographic,
    Locked, Constructor
};


struct FormatOption
{
    const char *name;       /* Public property / Открытое свойство. */
    Type type;              /* AS3 coercion / Приведение AS3. */
    const char *initial;    /* String default / Строка по умолчанию. */
    double numeric;        /* Numeric default / Число по умолчанию. */
    GlobalNative selector; /* Option table, or NoNative / Таблица параметров или NoNative. */
};


const FormatOption Options[] = {
    {"fontDescription", FontDescriptionType, 0, 0, NoNative},
    {"fontSize", NumberType, 0, 12, NoNative},
    {"color", UIntType, 0, 0, NoNative},
    {"alpha", NumberType, 0, 1, NoNative},
    {"textRotation", StringType, "auto", 0, NativeTextRotation},
    {"dominantBaseline", StringType, "roman", 0, NativeTextBaseline},
    {"alignmentBaseline", StringType, "useDominantBaseline", 0, NativeTextBaseline},
    {"baselineShift", NumberType, 0, 0, NoNative},
    {"kerning", StringType, "on", 0, NativeKerning},
    {"trackingRight", NumberType, 0, 0, NoNative},
    {"trackingLeft", NumberType, 0, 0, NoNative},
    {"locale", StringType, "en", 0, NoNative},
    {"breakOpportunity", StringType, "auto", 0, NativeBreakOpportunity},
    {"digitCase", StringType, "default", 0, NativeDigitCase},
    {"digitWidth", StringType, "default", 0, NativeDigitWidth},
    {"ligatureLevel", StringType, "common", 0, NativeLigatureLevel},
    {"typographicCase", StringType, "default", 0, NativeTypographicCase}
};


/* EN: The class slot doubles as the terminator for missing names.
 * RU: Поле класса служит также признаком отсутствующего имени. */
size_t format_field(const FVM_Value &name)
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


/* EN: Defaults borrow immutable strings and contain no allocated references.
 * RU: Значения по умолчанию заимствуют постоянные строки, без новых ссылок. */
void initial_format_value(size_t index, FVM_Value &out)
{
    if (index == Font)
    {
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_NULL;
    }
    else if (Options[index].type == StringType)
    {
        fvm_value_string(&out, Options[index].initial);
    }
    else
    {
        fvm_value_number(&out, Options[index].numeric);
    }
}


/* EN: Validate a coerced field and bound transparency before publication.
 * A null font is allowed only as the constructor's request for a default.
 * RU: Проверить приведённое поле и ограничить прозрачность до публикации.
 * Null для шрифта допустим лишь при запросе значения по умолчанию в конструкторе. */
FVM_Result validate_format(FVM_Context *context, size_t index, FVM_Value &value, bool constructor)
{
    if (index == Font)
    {
        if (constructor && value.type == FVM_VALUE_NULL)
        {
            return FVM_OK;
        }
        if (!library_instance(context, value, FontDescriptionType))
        {
            return raise_error(context, NativeTypeError, "Expected FontDescription",
                FVM_FTE_NULL_FIELD);
        }
    }
    else if (index == Size && value.number < 0)
    {
        return raise_error(context, NativeArgumentError, "Negative font size", 2004);
    }
    else if (index == Alpha)
    {
        if (value.number < 0)
        {
            fvm_value_number(&value, 0);
        }
        else if (value.number > 1)
        {
            fvm_value_number(&value, 1);
        }
    }
    else if (index != Locked && Options[index].type == StringType)
    {
        if (value.type != FVM_VALUE_STRING)
        {
            return raise_error(context, NativeTypeError, "Null ElementFormat field",
                FVM_FTE_NULL_FIELD);
        }
        if ((Options[index].selector != NoNative &&
            !text_engine_option_value(Options[index].selector, value)) ||
            (index == Dominant && core_name(value, "useDominantBaseline")))
        {
            return raise_error(context, NativeArgumentError, "Invalid ElementFormat selector",
                FVM_FTE_INVALID_OPTION);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: The caller holds all fields and the class through allocation.
 * Lock the font only after the new managed style has been fully initialized.
 * RU: Вызывающий удерживает поля и класс при выделении памяти.
 * Блокировать шрифт после полной инициализации управляемого стиля. */
FVM_Result publish_format(FVM_Context *context, const FVM_Value &klass,
                          const FVM_Value *fields, FVM_Value &out)
{
    FVM_Value created;
    const FVM_Result result = new_library_value(context, NativeElementFormat, created);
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
    lock_description(*fields[Font].object);
    out = created;
    return FVM_OK;
}
}


/* EN/RU: See element_format.hpp. / См. element_format.hpp. */
bool element_format_property(const FVM_Value &name)
{
    return format_field(name) != Constructor;
}


/* EN/RU: See element_format.hpp. / См. element_format.hpp. */
FVM_Result read_element_format(FVM_Object &record, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = format_field(name);
    if (index == Constructor && !core_name(name, "constructor"))
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&record, LibraryFirst + index);
    return FVM_OK;
}


/* [GC:] EN: Reject writes to locked or missing slots. A rejected font replacement
 * leaves both descriptions and the style unchanged.
 * RU: Отклонить запись в заблокированные или отсутствующие поля. При отказе
 * замена шрифта не меняет ни описания, ни стиль. */
FVM_Result write_element_format(FVM_Object &record, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = record.owner;
    const size_t index = format_field(name);
    if (index == Constructor)
    {
        return raise_error(context, NativeReferenceError, "Sealed ElementFormat",
            core_name(name, "constructor") ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (load_slot(&record, LibraryFirst + Locked).boolean)
    {
        return raise_error(context, NativeError, "ElementFormat is locked", 0);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result result = coerce(context, values[0], index == Locked ? BooleanType : Options[index].type);
    if (result == FVM_ERROR)
    {
        /* EN: Translate an incompatible native value into a catchable AS3 error.
         * RU: Преобразовать несовместимое нативное значение в перехватываемую ошибку AS3. */
        return raise_error(context, NativeTypeError, "Incompatible ElementFormat field",
            FVM_AVM2_COERCION_ERROR);
    }
    if (result == FVM_OK && index != Locked)
    {
        result = validate_format(context, index, values[0], false);
    }
    if (result == FVM_OK)
    {
        record.indexed[LibraryFirst + index] = values[0];
        if (index == Font)
        {
            lock_description(*values[0].object);
        }
    }
    return result;
}


/* EN/RU: See element_format.hpp. / См. element_format.hpp. */
void lock_element_format(FVM_Object &record)
{
    FVM_Value locked;
    fvm_value_boolean(&locked, true);
    record.indexed[LibraryFirst + Locked] = locked;
}


/* [GC:] EN: Retain the cloned font description through allocation of the style.
 * RU: Удерживать копию описания шрифта при выделении стиля. */
FVM_Result clone_element_format(FVM_Object &record, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(record.owner, NativeArgumentError, "clone takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> fields(Locked);
    FVM_ValueVectorRootScope roots(record.owner, fields);
    for (size_t i = 0; i < Locked; ++i)
    {
        fields[i] = load_slot(&record, LibraryFirst + i);
    }
    FVM_Value cloned;
    const FVM_Result result = clone_description(*fields[Font].object, 0, cloned);
    if (result != FVM_OK)
    {
        return result;
    }
    fields[Font] = cloned;
    return publish_format(record.owner, load_slot(&record, LibraryFirst + Constructor),
        fields.begin(), out);
}


/* [GC:] EN: Finish coercion before creating and locking any font description.
 * Use the current script's native class identity for a default description.
 * RU: Завершить приведение до создания и блокировки описания шрифта.
 * Для описания по умолчанию использовать класс текущего скрипта. */
FVM_Result LibraryOperation::construct_element_format(const FVM_Value &klass, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > Locked)
    {
        return raise_error(context, NativeArgumentError, "Too many ElementFormat arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> fields(Locked);
    FVM_ValueVectorRootScope roots(context, fields);
    for (size_t i = 0; i < Locked; ++i)
    {
        if (i >= count)
        {
            initial_format_value(i, fields[i]);
            continue;
        }
        fields[i] = args[i];
        FVM_Result result = frame_.coerce_operand(fields[i], Options[i].type, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = validate_format(context, i, fields[i], true);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (fields[Font].type == FVM_VALUE_NULL)
    {
        FVM_Value font_class;
        FVM_Result result = frame_.script_.read_class(NativeFontDescription, font_class);
        if (result == FVM_OK)
        {
            result = construct_description(font_class, 0, 0, fields[Font]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return publish_format(context, klass, fields.begin(), out);
}
}

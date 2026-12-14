/* Copyright (c) 2026 bhgv
 * EN: Read, snapshot and restore owner-local XML constructor settings.
 * RU: Читать, сохранять и восстанавливать настройки конструктора XML.
 */
#include "xml_settings.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "native_library.hpp"
#include "../core/native_call_guard.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Describe a Flash settings field and its optional Boolean storage member.
 * RU: Сопоставить поле настроек Flash с хранилищем логического значения. */
struct Setting
{
    const char *name;                  /* Guest property spelling. */
    bool FVM_XmlSettings::*boolean;     /* Null identifies the signed integer field. */
};

const Setting Fields[] = { /* Shared order for snapshots, updates and property lookup. */
    {"ignoreComments", &FVM_XmlSettings::ignore_comments},
    {"ignoreProcessingInstructions", &FVM_XmlSettings::ignore_instructions},
    {"ignoreWhitespace", &FVM_XmlSettings::ignore_whitespace},
    {"prettyPrinting", &FVM_XmlSettings::pretty_printing},
    {"prettyIndent", 0}
};
const size_t FieldCount = sizeof(Fields) / sizeof(*Fields); /* Number of supported settings. */


/* EN: Borrow the descriptor for one counted property name.
 * RU: Найти описание свойства по имени заданной длины. */
const Setting *field(const FVM_Value &name)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        if (core_name(name, Fields[i].name))
        {
            return &Fields[i];
        }
    }
    return 0;
}


/* EN: Box one primitive field of the supplied settings into out.
 * RU: Вынести простое поле настроек в значение out. */
void read_field(const FVM_XmlSettings &settings, const Setting &entry, FVM_Value &out)
{
    if (entry.boolean)
    {
        fvm_value_boolean(&out, settings.*entry.boolean);
    }
    else
    {
        fvm_value_number(&out, settings.pretty_indent);
    }
}


/* EN: Store a value already coerced to the descriptor's primitive type.
 * RU: Сохранить значение, уже приведённое к простому типу поля. */
void write_field(FVM_XmlSettings &settings, const Setting &entry, const FVM_Value &value)
{
    if (entry.boolean)
    {
        settings.*entry.boolean = value.boolean != 0;
    }
    else
    {
        settings.pretty_indent = static_cast<int>(value.number);
    }
}
}


/* EN/RU: See xml_settings.hpp. / См. xml_settings.hpp. */
FVM_Result read_xml_setting(const FVM_XmlSettings &settings, const FVM_Value &name, FVM_Value &out)
{
    const Setting *entry = field(name);
    if (!entry)
    {
        return FVM_NOT_FOUND;
    }
    read_field(settings, *entry, out);
    return FVM_OK;
}


/* EN/RU: See xml_settings.hpp. / См. xml_settings.hpp. */
FVM_Result write_xml_setting(FVM_Context *context, const FVM_Value &name, const FVM_Value &value)
{
    const Setting *entry = field(name);
    if (!entry)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value converted = value;
    const FVM_Result result = coerce(context, converted, entry->boolean ? BooleanType : IntType);
    if (result == FVM_OK)
    {
        write_field(context->xml_settings, *entry, converted);
    }
    return result;
}


/* EN/RU: See xml_settings.hpp. / См. xml_settings.hpp. */
size_t xml_settings_arity(const FVM_Value &name)
{
    if (core_name(name, "setSettings"))
    {
        return 1;
    }
    return core_name(name, "settings") || core_name(name, "defaultSettings") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::xml_settings(const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    FVM_XmlSettings &settings = context->xml_settings;
    const size_t arity = xml_settings_arity(name);
    if (count > arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of XML settings arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        FVM_NativeCallGuard guard(context);
        const FVM_Result result = frame_.construct_object(0, 0, out);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_XmlSettings values = core_name(name, "defaultSettings") ? FVM_XmlSettings() : settings;
        for (size_t i = 0; i < FieldCount; ++i)
        {
            read_field(values, Fields[i], out.object->properties[Fields[i].name]);
        }
        return FVM_OK;
    }
    fvm_value_undefined(&out);
    if (!count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
    {
        settings = FVM_XmlSettings();
    }
    else if (args[0].type == FVM_VALUE_OBJECT)
    {
        for (size_t i = 0; i < FieldCount; ++i)
        {
            const Setting &entry = Fields[i];
            FVM_Value key, value;
            fvm_value_string(&key, entry.name);
            const FVM_Result result = frame_.access_late(args[0], key, 0, value);
            if (result == FVM_NOT_FOUND)
            {
                continue;
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (value.type == (entry.boolean ? FVM_VALUE_BOOLEAN : FVM_VALUE_NUMBER))
            {
                const FVM_Result assigned = write_xml_setting(context, key, value);
                if (assigned != FVM_OK)
                {
                    return assigned;
                }
            }
        }
    }
    return FVM_OK;
}
}

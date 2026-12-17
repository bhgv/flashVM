/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Flash Player 9 authoring, printing and text service definitions.
 * RU: Связать определения авторских служб, печати и текста Flash Player 9.
 */
#include "player9_services.hpp"
#include "activation.hpp"
#include "instance.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const int AdfDefaultLevel = 4;  /* Default ADF quality level. */
const int AdfLowLevel = 3;      /* Smallest ADF cache profile. */
const int AdfHighLevel = 7;     /* Highest ADF cache profile. */
const int EnumArgument = 2008; /* Invalid member of an enumerated AS3 domain. */
const int ServiceUnavailable = 2015; /* Operation requires a native host. */
const char *const TextModes[] = {"default", "crt", "lcd"}; /* Context-wide display preference. */
const char *const AliasModes[] = {"normal", "advanced"};   /* Context-wide antialias preference. */

struct ServiceEntry
{
    GlobalNative id;          /* Declaring class or utility token. */
    const char *name;         /* Exact method name or null for a package function. */
    FVM_Player9Operation op;  /* Corresponding host request. */
    unsigned int arity;       /* Declared argument count. */
    Type params[4];           /* Coercion types of the passed values. */
    Type result;              /* Expected return type from the host. */
};

const ServiceEntry Entries[] = {
    {NativeTextRenderer, "setAdvancedAntiAliasingTable", FVM_PLAYER9_TEXT_TABLE, 4,
        {StringType, StringType, StringType, ArrayType}, VoidType},
    {NativeCustomActions, "installActions", FVM_PLAYER9_ACTIONS_ADD, 2, {StringType, StringType}, VoidType},
    {NativeCustomActions, "uninstallActions", FVM_PLAYER9_ACTIONS_REMOVE, 1, {StringType}, VoidType},
    {NativeCustomActions, "getActions", FVM_PLAYER9_ACTIONS_GET, 1, {StringType}, StringType},
    {NativeXmlUi, "getProperty", FVM_PLAYER9_XMLUI_GET, 1, {StringType}, StringType},
    {NativeXmlUi, "setProperty", FVM_PLAYER9_XMLUI_SET, 2, {StringType, StringType}, VoidType},
    {NativeXmlUi, "accept", FVM_PLAYER9_XMLUI_ACCEPT, 0, {AnyType}, VoidType},
    {NativeXmlUi, "cancel", FVM_PLAYER9_XMLUI_CANCEL, 0, {AnyType}, VoidType},
    {NativeMMExecute, 0, FVM_PLAYER9_MM_EXECUTE, 1, {StringType}, StringType},
    {NativeMMEndCommand, 0, FVM_PLAYER9_MM_END, 2, {BooleanType, StringType}, VoidType}
};


/* EN: Match an exact declaration without accessing guest properties.
 * RU: Найти точное объявление, не обращаясь к свойствам гостя. */
const ServiceEntry *find_entry(GlobalNative id, const FVM_Value *name)
{
    for (size_t i = 0; i < sizeof(Entries) / sizeof(*Entries); ++i)
    {
        const ServiceEntry &entry = Entries[i];
        if (entry.id == id && (name ? entry.name && core_name(*name, entry.name) : !entry.name))
        {
            return &entry;
        }
    }
    return 0;
}


/* [GC:] EN: Validate a host String response, or provide the empty response in the standalone player.
 * RU: Проверить строковый ответ хоста или вернуть пустой ответ в автономном плеере. */
FVM_Result call_host_entry(FVM_Context *context, const ServiceEntry &entry, const FVM_Value *args, FVM_Value &out)
{
    const FVM_Result result = player9_host(context, entry.op, entry.arity, args, out);
    if (result == FVM_UNSUPPORTED)
    {
        if (entry.result == StringType)
        {
            return fvm_value_string(&out, "");
        }
        return raise_error(context, NativeIllegalOperationError, "Player 9 host service is unavailable", ServiceUnavailable);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (entry.result == VoidType)
    {
        fvm_value_undefined(&out);
    }
    else if (out.type != FVM_VALUE_STRING && out.type != FVM_VALUE_NULL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN: Load the authoring registry or return an independent empty Array off-host.
 * RU: Получить реестр авторской среды либо вернуть отдельный пустой Array без хоста. */
FVM_Result custom_actions_list(FVM_Context *context, FVM_Value &out)
{
    const FVM_Result result = player9_host(context, FVM_PLAYER9_ACTIONS_LIST, 0, 0, out);
    if (result == FVM_OK)
    {
        return out.type == FVM_VALUE_OBJECT && out.object && out.object->resource_kind == FVM_RESOURCE_ARRAY ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (result != FVM_UNSUPPORTED)
    {
        return result;
    }
    FVM_Object *array = 0;
    const FVM_Result created = fvm_array_create_like(context, 0, 0, &array, true);
    if (created == FVM_OK)
    {
        out = object(array);
    }
    return created;
}


/* EN: Find a particular enum spelling after coercion, or return the size as a sentinel.
 * RU: Найти написание значения после приведения типа либо вернуть размер списка. */
size_t text_mode(const FVM_Value &value, const char *const *items, size_t count)
{
    size_t i = 0;
    while (i < count && !core_name(value, items[i]))
    {
        ++i;
    }
    return i;
}
}


/* EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
bool player9_class(GlobalNative id)
{
    return id >= NativePrintJob && id <= NativeProductManager;
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result read_player9(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                       const FVM_Value &name, FVM_Value &out)
{
    const bool instance = library_value_id(context, receiver) == id;
    if (id == NativePrintJob && instance)
    {
        return read_print_job(*receiver.object, name, out);
    }
    if (id == NativeProductManager && instance)
    {
        // ProductManager represented an Adobe-specific updater, absent in this host.
        // ProductManager представлял программу обновления Adobe, которой у этого хоста нет.
        if (core_name(name, "installed") || core_name(name, "running"))
        {
            fvm_value_boolean(&out, false);
            return FVM_OK;
        }
        if (core_name(name, "installedVersion"))
        {
            return fvm_value_string(&out, "");
        }
    }
    if (id == NativeCustomActions && !instance && core_name(name, "actionsList"))
    {
        return custom_actions_list(context, out);
    }
    if (id == NativeTextRenderer && !instance)
    {
        if (core_name(name, "maxLevel"))
        {
            out = number(context->player9_text_adf ? context->player9_text_adf : AdfDefaultLevel);
            return FVM_OK;
        }
        if (core_name(name, "displayMode"))
        {
            return fvm_value_string(&out, TextModes[context->player9_text_mode]);
        }
        if (core_name(name, "antiAliasType"))
        {
            return fvm_value_string(&out, AliasModes[context->player9_text_antialias]);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result write_player9(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        const FVM_Value &value)
{
    const GlobalNative id = builtin_class_id(context, receiver);
    if (id == NativeCustomActions && core_name(name, "actionsList"))
    {
        return raise_error(context, NativeReferenceError, "Cannot write actionsList", FVM_AVM2_READ_ONLY_ERROR);
    }
    if (id != NativeTextRenderer)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "maxLevel"))
    {
        FVM_Value level = value;
        const FVM_Result result = coerce(context, level, IntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (level.number != AdfDefaultLevel && level.number != AdfLowLevel && level.number != AdfHighLevel)
        {
            return raise_error(context, NativeArgumentError, "Invalid TextRenderer maxLevel", EnumArgument);
        }
        context->player9_text_adf = static_cast<int>(level.number);
        return FVM_OK;
    }
    const bool display = core_name(name, "displayMode");
    if (display || core_name(name, "antiAliasType"))
    {
        FVM_Value mode = value;
        const FVM_Result result = coerce(context, mode, StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t count = display ? sizeof(TextModes) / sizeof(*TextModes) : sizeof(AliasModes) / sizeof(*AliasModes);
        const size_t index = text_mode(mode, display ? TextModes : AliasModes, count);
        if (index == count)
        {
            return raise_error(context, NativeArgumentError, "Invalid TextRenderer mode", EnumArgument);
        }
        (display ? context->player9_text_mode : context->player9_text_antialias) = static_cast<unsigned int>(index);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
size_t player9_arity(GlobalNative id, bool instance, const FVM_Value &name)
{
    if (instance && id == NativePrintJob)
    {
        if (core_name(name, "start") || core_name(name, "send"))
        {
            return 0;
        }
        return core_name(name, "addPage") ? 4 : FVM_AVM2_NO_METHOD;
    }
    if (instance && id == NativeProductManager)
    {
        if (core_name(name, "launch"))
        {
            return 1;
        }
        return core_name(name, "download") ? 3 : FVM_AVM2_NO_METHOD;
    }
    const ServiceEntry *entry = instance ? 0 : find_entry(id, &name);
    return entry ? entry->arity : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result Player9Operation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if ((id == NativePrintJob && count) || (id == NativeProductManager && count != 1))
    {
        return raise_error(context, NativeArgumentError, "Invalid Player 9 constructor arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativePrintJob)
    {
        FVM_Result result = new_library_value(context, id, out);
        if (result == FVM_OK)
        {
            for (size_t i = LibraryFirst; i <= LibraryThird; ++i)
            {
                fvm_value_undefined(&out.object->indexed[i]);
            }
        }
        return result;
    }
    if (id == NativeProductManager)
    {
        FVM_Value product = args[0];
        const FVM_Result result = frame_.coerce_operand(product, StringType, FVM_AVM2_NO_CLASS);
        return result == FVM_OK ? new_library_value(context, id, out) : result;
    }
    return raise_error(context, NativeArgumentError, "Player 9 static class cannot be constructed",
        FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result Player9Operation::call(const FVM_Value &receiver, GlobalNative id, bool instance, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t arity = player9_arity(id, instance, name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    const bool page = id == NativePrintJob && arity;
    const size_t minimum = page ? 1 : id == NativeProductManager && arity == 3 ? 2 : arity;
    if (count < minimum || count > arity)
    {
        return raise_error(context, NativeArgumentError, "Invalid Player 9 method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const ServiceEntry *entry = instance ? 0 : find_entry(id, &name);
    const Type print_types[] = {SpriteType, RectangleType, PrintJobOptionsType, IntType};
    const Type products[] = {StringType, StringType, ArrayType};
    const Type *types = entry ? entry->params : page ? print_types : products;
    fvm_detail::vector<FVM_Value> values(arity);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < arity; ++i)
    {
        default_value(types[i], values[i]);
        if (i < count)
        {
            values[i] = args[i];
            const FVM_Result result = frame_.coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    fvm_value_undefined(&out);
    if (entry)
    {
        return call_host_entry(context, *entry, values.begin(), out);
    }
    if (id == NativePrintJob)
    {
        if (page && values[0].type != FVM_VALUE_OBJECT)
        {
            return raise_error(context, NativeTypeError, "PrintJob.addPage requires a Sprite", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
        }
        return call_print_job(*receiver.object, name, arity, values.begin(), out);
    }
    fvm_value_boolean(&out, false);
    return FVM_OK;
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result Player9Operation::global(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const ServiceEntry *entry = find_entry(id, 0);
    const size_t arity = entry ? entry->arity : 1;
    if (count != arity)
    {
        return raise_error(script.context, NativeArgumentError, "Invalid Player 9 utility arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(arity);
    FVM_ValueVectorRootScope roots(script.context, values);
    for (size_t i = 0; i < arity; ++i)
    {
        values[i] = args[i];
        const FVM_Result result = frame_.coerce_operand(values[i], entry ? entry->params[i] : StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_value_undefined(&out);
    return entry ? call_host_entry(script.context, *entry, values.begin(), out) : dump_player9_heap(script, values[0]);
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Dispatch Player 9 System commands through the admitted owner.
 * RU: Передавать команды System Player 9 разрешившему их владельцу.
 */
#include "activation.hpp"
#include "library_gc_hint.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "player9_services.hpp"
#include "../standard/connection/connections.hpp"
#include "flashvm/gc.h"

#define FVM_AVM2_CLIPBOARD_NULL_ARGUMENT 2007 /* Required clipboard text was null. */
#define FVM_AVM2_CLIPBOARD_INPUT_REQUIRED 2176 /* Clipboard entry outside native input. */

namespace fvm_avm2
{


/* EN/RU: See library_gc_hint.hpp. / См. library_gc_hint.hpp. */
bool system_gc_hint_trait(GlobalNative id, const FVM_Value &name)
{
    return id == NativeSystem && core_name(name, "pauseForGCIfCollectionImminent");
}


/* EN/RU: See library_gc_hint.hpp. / См. library_gc_hint.hpp. */
bool system_gc_hint_admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && native_api_level(movie->swf_version, movie->api_profile) >= FVM_AVM2_API_FP11_0;
}


/* [GC:] EN: Coerce the optional argument and invoke the shared owner GC hint.
 * RU: Преобразовать необязательный аргумент и вызвать общую подсказку GC. */
FVM_Result LibraryOperation::system_gc_hint(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (!system_gc_hint_admitted(context))
    {
        return FVM_NOT_FOUND;
    }
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of GC hint arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    double imminence = 0.75;
    if (count)
    {
        FVM_Value value = args[0];
        const FVM_Result converted = frame_.coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
        imminence = value.number;
    }
    fvm_value_undefined(&out);
    return fvm_gc_collect_if_imminent(context, imminence, 0, 0);
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::system_method(const FVM_Value &name, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    fvm_value_undefined(&out);
    if (core_name(name, "gc"))
    {
        unsigned long reclaimed = 0;
        return fvm_gc_collect(context, &reclaimed);
    }

    const bool clipboard = core_name(name, "setClipboard");
    const bool exit = core_name(name, "exit");
    const bool pause = core_name(name, "pause");
    const FVM_Player9Operation operation = clipboard ? FVM_PLAYER9_CLIPBOARD_TEXT :
        exit ? FVM_PLAYER9_SYSTEM_EXIT : pause ? FVM_PLAYER9_SYSTEM_PAUSE : FVM_PLAYER9_SYSTEM_RESUME;
    FVM_Value value;
    if (clipboard || exit)
    {
        value = args[0];
        const FVM_Result converted = frame_.coerce_operand(value, clipboard ? StringType : UIntType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (clipboard && value.type == FVM_VALUE_NULL)
        {
            return raise_error(context, NativeTypeError, "Clipboard text must be non-null.",
                               FVM_AVM2_CLIPBOARD_NULL_ARGUMENT);
        }
        if (clipboard && !context->player9_input_gesture)
        {
            return raise_error(context, NativeSecurityError, "Clipboard writes require native input.",
                               FVM_AVM2_CLIPBOARD_INPUT_REQUIRED);
        }
    }
    const bool has_argument = clipboard || exit;
    const fvm_connections::Origin origin = fvm_connections::origin(context, frame_.script_.root);
    FVM_Value host_args[2];
    const FVM_Result source = fvm_value_string_bytes(host_args, origin.source.c_str(), origin.source.size());
    if (source != FVM_OK)
    {
        return source;
    }
    if (has_argument)
    {
        host_args[1] = value;
    }
    FVM_Value ignored;
    const FVM_Result result = player9_host(context, operation, has_argument ? 2 : 1, host_args, ignored);
    if (result == FVM_UNSUPPORTED || result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result == FVM_OK && !has_argument)
    {
        context->player9_system_paused = pause;
    }
    return result;
}

/* [GC:] EN: Request a host settings panel for the executing movie.
 * RU: Запросить панель настроек хоста для выполняемого фильма. */
FVM_Result ServiceOperation::security_settings(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    FVM_Value panel;
    fvm_value_string(&panel, "default");
    if (count)
    {
        panel = args[0];
        const FVM_Result converted = frame_.coerce_operand(panel, StringType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (panel.type == FVM_VALUE_NULL)
        {
            fvm_value_string(&panel, "default");
        }
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context, frame_.script_.root);
    FVM_Value host_args[2];
    host_args[1] = panel;
    const FVM_Result counted = fvm_value_string_bytes(host_args, origin.source.c_str(), origin.source.size());
    if (counted != FVM_OK)
    {
        return counted;
    }
    FVM_Value ignored;
    const FVM_Result result = player9_host(context, FVM_PLAYER9_SHOW_SETTINGS, 2, host_args, ignored);
    fvm_value_undefined(&out);
    return result == FVM_UNSUPPORTED || result == FVM_NOT_FOUND ? FVM_OK : result;
}
}

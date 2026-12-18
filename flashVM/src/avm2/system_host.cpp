/* Copyright (c) 2026 bhgv
 * [GC:] EN: Dispatch Player 9 System commands through the admitted owner.
 * RU: Передавать команды System Player 9 разрешившему их владельцу.
 */
#include "activation.hpp"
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

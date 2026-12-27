/* Copyright (c) 2026 bhgv
 * EN: Translate Mouse cursor names to owner-local host requests.
 * RU: Преобразовать имена Mouse в запросы хоста контекста.
 */
#include "library_cursor.hpp"
#include "abc_ids.h"
#include "builtin_version.hpp"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "activation.hpp"
#include "flashvm/mouse.h"
#include "flashvm/cursor_image.h"

namespace fvm_avm2
{
namespace
{
struct CursorEntry
{
    FVM_CursorKind kind;
    const char *constant;
    const char *value;
};

const CursorEntry Cursors[] = {
    {FVM_CURSOR_AUTO, "AUTO", "auto"},
    {FVM_CURSOR_ARROW, "ARROW", "arrow"},
    {FVM_CURSOR_BUTTON, "BUTTON", "button"},
    {FVM_CURSOR_HAND, "HAND", "hand"},
    {FVM_CURSOR_IBEAM, "IBEAM", "ibeam"}
};


/* EN: Use the calling domain, never the main stage's SWF header.
 * RU: Использовать вызывающий домен, а не заголовок SWF главной сцены. */
FVM_AVM2ApiProfile level(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie ? native_api_level(movie->swf_version, movie->api_profile) : FVM_AVM2_API_FP9;
}
}


/* EN/RU: See library_cursor.hpp. / См. library_cursor.hpp. */
FVM_Result read_cursor_member(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    const FVM_AVM2ApiProfile api = level(context);
    if (id == NativeMouseCursor)
    {
        for (size_t i = 0; i < sizeof(Cursors) / sizeof(*Cursors); ++i)
        {
            if (core_name(name, Cursors[i].constant))
            {
                if (api < FVM_AVM2_API_FP10_0)
                {
                    return raise_error(context, NativeReferenceError, "Unavailable MouseCursor constant",
                        FVM_AVM2_SEALED_READ_ERROR);
                }
                return fvm_value_string(&out, Cursors[i].value);
            }
        }
        return FVM_NOT_FOUND;
    }
    const bool method = core_name(name, "registerCursor") || core_name(name, "unregisterCursor");
    if (method)
    {
        return api < FVM_AVM2_API_FP10_2 ?
            raise_error(context, NativeReferenceError, "Unavailable Mouse method", FVM_AVM2_SEALED_READ_ERROR) :
            FVM_NOT_FOUND; /* EN/RU: Bind the admitted method. / Связать допущенный метод. */
    }
    const bool shape = core_name(name, "cursor");
    const bool persistent = core_name(name, "supportsCursor");
    const bool native = core_name(name, "supportsNativeCursor");
    if (!shape && !persistent && !native)
    {
        return FVM_NOT_FOUND;
    }
    /* EN: A known but unavailable member raises a script exception, not a VM lookup error.
     * RU: Известный, но недоступный член вызывает исключение AS, а не ошибку поиска VM. */
    if ((shape && api < FVM_AVM2_API_FP10_0) ||
        (persistent && api < FVM_AVM2_API_FP10_1) ||
        (native && api < FVM_AVM2_API_FP10_2))
    {
        return raise_error(context, NativeReferenceError, "Unavailable Mouse member",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (native)
    {
        int supported = 0;
        const FVM_Result result = fvm_input_get_cursor_native(context, &supported);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&out, supported);
        }
        return result;
    }
    FVM_CursorState state;
    state.struct_size = sizeof(state);
    const FVM_Result result = fvm_input_get_cursor_state(context, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    if (persistent)
    {
        fvm_value_boolean(&out, state.persistent);
        return FVM_OK;
    }
    if (state.kind == FVM_CURSOR_CUSTOM)
    {
        /* [GC:] EN: Convert copied bytes to a managed string, never return registry storage.
         * RU: Создать управляемую строку из копии, не выдавать память реестра. */
        char bytes[FVM_CURSOR_IMAGE_NAME_BYTES + 1U];
        unsigned short units[FVM_CURSOR_IMAGE_NAME_BYTES];
        size_t length = 0, count = 0;
        FVM_Value borrowed;
        FVM_Result read = fvm_input_get_cursor_name(context, bytes, sizeof(bytes), &length);
        if (read == FVM_OK)
        {
            read = fvm_value_string_bytes(&borrowed, bytes, length);
        }
        if (read == FVM_OK)
        {
            read = fvm_value_get_utf16(&borrowed, units, FVM_CURSOR_IMAGE_NAME_BYTES, &count);
        }
        return read == FVM_OK ? fvm_value_string_utf16(context, units, count, &out) : read;
    }
    for (size_t i = 0; i < sizeof(Cursors) / sizeof(*Cursors); ++i)
    {
        if (state.kind == Cursors[i].kind)
        {
            return fvm_value_string(&out, Cursors[i].value);
        }
    }
    return FVM_ERROR;
}


/* EN/RU: See library_cursor.hpp. / См. library_cursor.hpp. */
FVM_Result write_cursor_member(FVM_Context *context, const FVM_Value &key, const FVM_Value &input)
{
    const FVM_AVM2ApiProfile api = level(context);
    const bool shape = core_name(key, "cursor");
    const bool persistent = core_name(key, "supportsCursor");
    const bool native = core_name(key, "supportsNativeCursor");
    if (!shape && !persistent && !native)
    {
        return FVM_NOT_FOUND;
    }
    if ((shape && api < FVM_AVM2_API_FP10_0) ||
        (persistent && api < FVM_AVM2_API_FP10_1) ||
        (native && api < FVM_AVM2_API_FP10_2))
    {
        return raise_error(context, NativeReferenceError, "Unavailable Mouse member",
            FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (!shape)
    {
        return raise_error(context, NativeReferenceError, "Read-only Mouse property",
            FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value name = input;
    const FVM_Result result = coerce(context, name, StringType);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < sizeof(Cursors) / sizeof(*Cursors); ++i)
    {
        if (core_name(name, Cursors[i].value))
        {
            return fvm_input_set_cursor_kind(context, Cursors[i].kind);
        }
    }
    /* EN: Only FP10.2+ may select a registered custom name through AS3.
     * RU: Только FP10.2+ выбирает зарегистрированное собственное имя из AS3. */
    if (api >= FVM_AVM2_API_FP10_2 && name.type == FVM_VALUE_STRING)
    {
        const FVM_Result selected = fvm_input_select_cursor(context, name.string, fvm_value_string_size(&name));
        if (selected != FVM_NOT_FOUND && selected != FVM_INVALID_ARGUMENT)
        {
            return selected;
        }
    }
    return raise_error(context, NativeArgumentError, "Invalid Mouse.cursor", 2008);
}
}

/* Copyright (c) 2026 bhgv
 * EN: Dispatch URL requests from bytecode, C and the standard getURL function.
 * RU: Передача запросов URL из байткода, C и стандартной функции getURL. */
#include "../encoding_constants.h"
#include "../../standard/url_constants.h"
#include "../../standard/url_encoding.hpp"
#include "flashvm/avm1.h"
#include "support.hpp"
#include "execution_roots.h"


/* Execute value semantics with validation and allocation failure containment. */
extern "C" FVM_Result fvm_exec_url(FVM_Context *c, const FVM_Value *url, const FVM_Value *target, unsigned int flags)
{
    if (!c || fvm_validate_value(c, url) != FVM_OK || fvm_validate_value(c, target) != FVM_OK ||
        (flags & ~FVM_AVM1_URL_VALID_FLAGS) || (flags & FVM_AVM1_URL_METHOD_MASK) == FVM_AVM1_URL_INVALID_METHOD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        FVM_ExecutionRoots roots(c, FVM_URL_ROOT_COUNT);
        roots.values[FVM_URL_URL_INPUT_ROOT] = *url;
        roots.values[FVM_URL_TARGET_INPUT_ROOT] = *target;
        FVM_Result status =
            fvm_avm1_string(c, roots.values[FVM_URL_TARGET_INPUT_ROOT], &roots.values[FVM_URL_TARGET_TEXT_ROOT]);
        if (status == FVM_OK)
        {
            status = fvm_avm1_string(c, roots.values[FVM_URL_URL_INPUT_ROOT], &roots.values[FVM_URL_URL_TEXT_ROOT]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        fvm_value_number(&roots.values[FVM_URL_FLAGS_ROOT], flags);
        /* Copy the sink before delivery so replacement applies to the next request. */
        FVM_NativeEntry sink = c->avm1_url;
        if (!sink.callback)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Value ignored;
        fvm_value_undefined(&ignored);
        {


            /* [GC:] Host URL callbacks share the ordinary native collection barrier. */
            FVM_NativeCallGuard guard(c);
            status =
                sink.callback(c, c->global, FVM_URL_SINK_ARGUMENT_COUNT, roots.values.begin(), &ignored, sink.userdata);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Dispatch count arguments on the owner. URL and target use the common AVM1 coercion.
 * Return the host status with an undefined script result. A missing target uses the current window.
 * RU: Передать аргументы из потока-владельца штатной службе AVM1. Вернуть статус хоста,
 * результат скрипта undefined. При отсутствии цели передать обозначение текущего окна. */
FVM_Result fvm_builtin_get_url(FVM_Context *context, FVM_Object *, unsigned int count,
    const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (!count || !args)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->swf_loaded && context->swf_info.version < FVM_URL_GET_MIN_SWF_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    unsigned int flags = FVM_AVM1_URL_METHOD_NONE;
    if (count > 2 && args[2].type != FVM_VALUE_UNDEFINED && args[2].type != FVM_VALUE_NULL)
    {
        FVM_Value method;
        const FVM_Result result = fvm_avm1_string(context, args[2], &method);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t size = fvm_string_size(method);
        if (size == 3 && !std::memcmp(method.string, "GET", 3))
        {
            flags = FVM_AVM1_URL_METHOD_GET;
        }
        else if (size == 4 && !std::memcmp(method.string, "POST", 4))
        {
            flags = FVM_AVM1_URL_METHOD_POST;
        }
        else if (size)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (flags != FVM_AVM1_URL_METHOD_NONE && context->swf_loaded &&
        context->swf_info.version < FVM_URL_GET_METHOD_SWF_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value target;
    fvm_value_string(&target, "");
    if (count > 1 && args[1].type != FVM_VALUE_UNDEFINED && args[1].type != FVM_VALUE_NULL)
    {
        target = args[1];
    }
    return fvm_exec_url(context, args, &target, flags);
}

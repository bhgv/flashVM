/* FlashVM: native reference bridges preserve interpreter scope selection and rooted operands. */
#include "../core/crash_internal.hpp"
#include "internal.hpp"
#include "function_constants.h"
#include "../avm1/function_definition.hpp"
#include "../avm1/action_codes.h"
#include "../standard/function_state.hpp"
#include "../avm1/operand_stack.hpp"
#include "../avm1/operand_constants.h"
#include "flashvm/movieclip.h"

namespace
{


/* Match the interpreter's selected target, including root recovery after a missing SetTarget. */
FVM_Result target(FVM_JitInvocation *s, FVM_Object **out)
{
    FVM_Context *c = s->context;
    *out = s->frame->receiver;
    if (!c->avm1_target_active || !c->avm1_base_clip)
    {
        return FVM_OK;
    }
    if (c->avm1_target_clip)
    {
        *out = c->avm1_target_clip;
        return FVM_OK;
    }
    FVM_Value root;
    FVM_Result status = fvm_value_string(&root, "/");
    return status == FVM_OK ? fvm_movieclip_resolve_path(c, c->avm1_base_clip, root, out) : status;
}


/* Return the current lexical object; the prepared activation retains this chain. */
FVM_Object *scope(FVM_Context *c)
{
    return c->lexical_scopes.empty() ? 0 : c->lexical_scopes.back();
}


/* Writes/declarations use global fallback for a receiver that is not a MovieClip. */
FVM_Object *destination(FVM_Context *c, FVM_Object *selected)
{
    return selected && selected->resource_kind == FVM_RESOURCE_MOVIECLIP ? selected : c->global;
}


/* Retain the interpreter's explicit script-this independently from the selected target. */
FVM_Object *receiver(FVM_JitInvocation *s)
{
    return s->context->script_this ? s->context->script_this : s->frame->receiver;
}
} // namespace


/* [GC:] Keep name/value in the invocation's rooted vector through conversions and setters. */
FVM_Result fvm_jit_set_variable(FVM_JitInvocation *s, unsigned int)
{
    FVM_Context *c = s->context;
    FVM_Result status = fvm_avm1_require_operands(c->swf_loaded, *s->stack, FVM_AVM1_VARIABLE_WRITE_OPERAND_COUNT);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t first = s->stack->size() - FVM_AVM1_VARIABLE_WRITE_OPERAND_COUNT;
    if (!c->swf_loaded && (*s->stack)[first].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    FVM_Object *selected = 0;
    status = target(s, &selected);
    if (status == FVM_OK)
    {
        status = fvm_exec_variable_set(
            c, scope(c), destination(c, selected), receiver(s), &(*s->stack)[first], &s->stack->back());
    }
    if (status == FVM_OK)
    {
        fvm_gc_resize_raw_values(s->context, *s->stack, first);
    }
    return status;
}


/* [GC:] Prepared activation identity and operands survive collecting declaration callbacks. */
FVM_Result fvm_jit_declare_variable(FVM_JitInvocation *s, unsigned int initialized)
{
    FVM_Context *c = s->context;
    size_t count = initialized ? FVM_AVM1_DECLARE_INITIALIZED_OPERANDS : FVM_AVM1_DECLARE_ONLY_OPERANDS;
    FVM_Result status = fvm_avm1_require_operands(c->swf_loaded, *s->stack, count);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t first = s->stack->size() - count;
    FVM_Object *selected = 0;
    status = target(s, &selected);
    if (status == FVM_OK)
    {
        status = fvm_exec_variable_declare(c,
                                           scope(c),
                                           s->frame->activation,
                                           destination(c, selected),
                                           receiver(s),
                                           initialized,
                                           &(*s->stack)[first],
                                           initialized ? &s->stack->back() : 0);
    }
    if (status == FVM_OK)
    {
        fvm_gc_resize_raw_values(s->context, *s->stack, first);
    }
    return status;
}


/* [GC:] Do not pop owner/key/value until the shared member service has completed its callbacks. */
FVM_Result fvm_jit_member(FVM_JitInvocation *s, unsigned int write)
{
    size_t count = write ? FVM_AVM1_SET_MEMBER_OPERANDS : FVM_AVM1_GET_MEMBER_OPERANDS;
    FVM_Result status = fvm_avm1_require_operands(s->context->swf_loaded, *s->stack, count);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t first = s->stack->size() - count;
    FVM_Value result;
    status = fvm_exec_member(s->context,
                             write,
                             &(*s->stack)[first],
                             &(*s->stack)[first + FVM_AVM1_MEMBER_NAME_OFFSET],
                             write ? &(*s->stack)[first + FVM_AVM1_MEMBER_VALUE_OFFSET] : 0,
                             &result);
    if (status == FVM_OK)
    {
        if (write)
        {
            fvm_gc_resize_raw_values(s->context, *s->stack, first);
        }
        else
        {
            fvm_gc_store_raw_value(s->context, (*s->stack)[first], result);
            fvm_gc_pop_raw_value(s->context, *s->stack);
        }
    }
    return status;
}


/* [GC:] Preserve explicit owner/key until deletion returns its versioned Boolean result. */
FVM_Result fvm_jit_delete_member(FVM_JitInvocation *s, unsigned int)
{
    FVM_Result status = fvm_avm1_require_operands(s->context->swf_loaded, *s->stack, FVM_AVM1_DELETE_MEMBER_OPERANDS);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t first = s->stack->size() - FVM_AVM1_DELETE_MEMBER_OPERANDS;
    FVM_Value result;
    status = fvm_exec_delete_member(s->context, &(*s->stack)[first], &s->stack->back(), &result);
    if (status == FVM_OK)
    {
        fvm_gc_store_raw_value(s->context, (*s->stack)[first], result);
        fvm_gc_pop_raw_value(s->context, *s->stack);
    }
    return status;
}


/* [GC:] Qualified reference coercion and path getters run while name/environment stay rooted. */
FVM_Result fvm_jit_delete_reference(FVM_JitInvocation *s, unsigned int)
{
    FVM_Context *c = s->context;
    FVM_Result status = fvm_avm1_require_value(c->swf_loaded, *s->stack);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *selected = 0;
    FVM_Value result;
    status = target(s, &selected);
    if (status == FVM_OK)
    {
        status = fvm_exec_delete_reference(c, scope(c), selected, receiver(s), &s->stack->back(), &result);
    }
    if (status == FVM_OK)
    {
        fvm_gc_store_raw_value(s->context, s->stack->back(), result);
    }
    return status;
}


/* [GC:] Publish a new closure while retaining it through target resolution and setters. */
FVM_Result fvm_jit_define_function(FVM_JitInvocation *s, unsigned int index)
{
    if (index >= s->code->constants.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::string &encoded = s->code->constants[index].text;
    if (encoded.size() < FVM_JIT_FUNCTION_PAYLOAD_OFFSET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *data = (const unsigned char *)encoded.data();
    size_t length =
        data[FVM_JIT_FUNCTION_LENGTH_OFFSET] | ((size_t)data[FVM_JIT_FUNCTION_LENGTH_OFFSET + 1] << FVM_JIT_BYTE_BITS);
    FVM_Context *c = s->context;
    FVM_FunctionRecord record;
    if (!fvm_function_record(data,
                             encoded.size(),
                             FVM_JIT_FUNCTION_PAYLOAD_OFFSET,
                             length,
                             record,
                             data[0] == FVM_AVM1_ACTION_DEFINE_FUNCTION2,
                             c->swf_loaded))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!record.name_size && s->stack->size() >= FVM_JIT_MAX_STACK)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ScriptFunction fn;
    FVM_Result status = fvm_avm1_prepare_function(data, record, c->swf_loaded, s->pool, fn);
    if (status != FVM_OK)
    {
        return status;
    }


    fn.origin = fvm_debug_child_origin(c, c->debug_offset + record.body, record.size);
    FVM_ExecutionRoots roots(c, FVM_JIT_FUNCTION_ROOT_COUNT);
    FVM_Object *object = 0;
    status = fvm_function_make_script(c, fn, scope(c), &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value &value = roots.values[FVM_JIT_FUNCTION_VALUE_ROOT];
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    if (!record.name_size)
    {
        s->stack->push_back(value);
        return FVM_OK;
    }
    c->script_functions[fn.name] = fn;
    FVM_Object *selected = 0;
    status = target(s, &selected);
    FVM_Value &name = roots.values[FVM_JIT_FUNCTION_NAME_ROOT];
    if (status == FVM_OK)
    {
        status = fvm_value_string_bytes(&name, fn.name.data(), fn.name.size());
    }
    if (status == FVM_OK)
    {
        status = fvm_exec_variable_declare(c,
                                           scope(c),
                                           s->frame->activation,
                                           destination(c, selected),
                                           receiver(s),
                                           FVM_EXEC_DECLARE_INITIALIZED,
                                           &name,
                                           &value);
    }
    return status;
}


/* [GC:] The caller roots the caught value while shared assignment can invoke setters. */
FVM_Result fvm_jit_bind_catch(FVM_JitInvocation *s, const char *name, const FVM_Value *value)
{
    FVM_Value binding;
    FVM_Result status = fvm_value_string(&binding, name);
    FVM_Object *selected = 0;
    if (status == FVM_OK)
    {
        status = target(s, &selected);
    }
    if (status == FVM_OK)
    {
        status = fvm_exec_variable_set(
            s->context, scope(s->context), destination(s->context, selected), receiver(s), &binding, value);
    }
    return status;
}

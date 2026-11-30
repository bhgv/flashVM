/* Copyright (c) 2026 bhgv
 * EN: Dispatch mounted StyxRPC functions from typed Dis frames and measure their caller.
 * RU: Выполнить вызовы смонтированных функций StyxRPC из кадра Dis и измерить задержку у клиента.
 */
#ifdef DVM_TERMINAL_LAUNCH
#include "../../../lib/styxrpc/src/call_diagnostics.h"
#endif


/* [GC:] EN: Run one resolved bound export, then write back its checked result.
 * RU: Выполнить вызов выбранного экспорта и записать проверенный результат. */
static void invoke_export(void *frame, Module *module, Type *expected_type, DVM_ScalarFiles *files)
{
    DirectFrame call;
    if (files && (files->signature == DVM_REF_PAIR_SIGNATURE || files->ref_profile == STYX_REF_PAIR_REQUEST_TAG))
    {
        dvm_ref_pair_entry(frame, expected_type, files);
        return;
    }
    if (files && ((files->dynamic && !files->ref_profile) || files->signature == DVM_CALL_LIST_SIGNATURE))
    {
        if (files->explicit_end == STYX_CALL_RECORD_FRAMING)
        {
            dvm_managed_call_entry(frame, expected_type, files);
        }
        else
        {
            dvm_call_list_entry(frame, expected_type, files);
        }
        return;
    }
    if (files && (files->signature == DVM_REF_SIGNATURE || files->ref_profile == STYX_REF_REQUEST_TAG))
    {
        dvm_ref_entry(frame, expected_type, files);
        return;
    }
    if (files && files->signature == DVM_TUPLE_SIGNATURE)
    {
        dvm_tuple_entry(frame, expected_type, files);
        return;
    }
    uintptr_t address = (uintptr_t)frame;
    uintptr_t end = (uintptr_t)DVM_R.SP;
    if (!frame || frame == H || frame != (void *)DVM_R.FP || address > end || end - address < sizeof(call))
    {
        error(exBounds);
    }
    Type *frame_type;
    memcpy(&frame_type, (unsigned char *)frame + offsetof(Frame, t), sizeof(frame_type));
    if (frame_type && frame_type != expected_type)
    {
        error(exModule);
    }
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(DirectFrame, ret), sizeof(*call.ret));
    unsigned long request_tag = module->dev;
    unsigned long reply_tag = module->qid.vers;
    DVM_Namespace *group = dvm_namespace_current_group();
    if (!group)
    {
        error("remote scalar call not sent");
    }
    unsigned long independent = SCALAR_IDLE;
    unsigned long *state = !files ? &module->mtime : files->duplex ? &independent : &files->state;
    ulong expected = SCALAR_IDLE;
    if (!__atomic_compare_exchange_n(state, &expected, SCALAR_BUSY, 0,
            __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        error(expected == SCALAR_BUSY ? "remote scalar route busy" : "remote scalar route retired");
    }
    if (waserror())
    {
        __atomic_store_n(state, SCALAR_RETIRED, __ATOMIC_RELEASE);
        nexterror();
    }
    WORD result = 0;
    const char *failure = scalar_value(group, "/scalar/request", "/scalar/reply",
        request_tag, reply_tag, call.value, &result, files);
    __atomic_store_n(state, !failure || failure == owner_error ? SCALAR_IDLE : SCALAR_RETIRED,
        __ATOMIC_RELEASE);
    poperror();
    if (failure)
    {
        error((char *)failure);
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


#ifdef DVM_TERMINAL_LAUNCH

/* EN: Classify the actual loaded schema used by the native call adapter.
 * RU: Классифицировать загруженную схему нативного вызова. */
static StyxRpcCallKind profile_kind(const DVM_ScalarFiles *files)
{
    if (!files || !files->shape.arguments[0])
    {
        return STYXRPC_CALL_SCALAR;
    }
    if (strchr(files->shape.arguments, 'c') || strchr(files->shape.result, 'c'))
    {
        return STYXRPC_CALL_CHANNEL;
    }
    if (styxmanaged_graph_tag(files->managed_tag))
    {
        return STYXRPC_CALL_GRAPH;
    }
    return files->dynamic ? STYXRPC_CALL_MANAGED : STYXRPC_CALL_SCALAR;
}
#endif


/* [GC:] EN: Invoke the identified export on the current owner. A profiled
 * error is reported before normal Dis unwinding resumes.
 * RU: Вызвать выбранный экспорт в текущем потоке. При профилировании
 * зарегистрировать ошибку перед продолжением обычного выхода Dis. */
void dvm_scalar_entry(void *frame, unsigned index)
{
    Module *module = DVM_R.M->m;
    DVM_ScalarFiles *files = module->scalar_files;
    unsigned ordinal = index;
    for (; files && index; --index)
    {
        files = files->next;
    }
    if (index)
    {
        error(exModule);
    }
    Type *expected_type = module->ext[ordinal].frame;
#ifdef DVM_TERMINAL_LAUNCH
    StyxRpcCallSample sample = styxrpc_call_started(profile_kind(files), module->path,
        files && files->name[0] ? files->name : module->ext[ordinal].name);
    if (sample.start)
    {
        if (waserror())
        {
            styxrpc_call_raised(&sample);
            nexterror();
        }
        invoke_export(frame, module, expected_type, files);
        poperror();
        styxrpc_call_finished(&sample, STYXRPC_CALL_OK);
        return;
    }
#endif
    invoke_export(frame, module, expected_type, files);
}

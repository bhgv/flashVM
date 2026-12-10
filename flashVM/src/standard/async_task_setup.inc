/* Copyright (c) 2026 bhgv
 * EN: Configure the native services and diagnostic policy of future detached tasks.
 * RU: Настраивать нативные службы и диагностику будущих отделённых задач.
 */


/* EN/RU: See async_worker.h. / См. async_worker.h. */
extern "C" void fvm_async_worker_setup(FVM_Context *owner, const FVM_AsyncWorkerSetup *setup)
{
    const FVM_AsyncFaultReporter reporter = owner->async_setup.report_fault;
    owner->async_setup = *setup;
    owner->async_setup.capture = 0;
    owner->async_setup.input_holds = 0;
    owner->async_setup.program = 0;
    owner->async_setup.release_program = 0;
    owner->async_setup.object_result = 0;
    owner->async_setup.report_fault = reporter;
    owner->async_setup.fault_sources = 0;
    owner->async_setup.fault_entry[0] = 0;
}


/* EN/RU: See async_worker.h. / См. async_worker.h. */
extern "C" void fvm_async_worker_fault_reporter(FVM_Context *owner, FVM_AsyncFaultReporter reporter)
{
    owner->async_setup.report_fault = reporter;
}


/* [GC:] EN: Retain the source catalog and copy an existing call binding for
 * a worker using setup. Read rooted function, binding and call state on context's thread.
 * RU: Удержать каталог и скопировать привязку вызова для потока с настройкой
 * setup. Читать удерживаемые function, binding и состояние вызова в потоке context. */
static void prepare_fault_context(FVM_Context *context, FVM_Object *function, FVM_Object *binding,
                                  FVM_AsyncWorkerSetup *setup)
{
    if (!setup->report_fault)
    {
        return;
    }
    setup->fault_sources = fvm_debug_retain_sources(context);
    const FVM_CrashActivation *caller = context->crash.active;
    const FVM_Object *candidate = context->calling_function;
    if (!binding || !candidate || candidate->invocable.userdata != binding)
    {
        candidate = function;
    }
    const char *name = fvm_script_binding_name(context, candidate, context->calling_owner,
        caller ? caller->base_clip : 0, caller ? caller->activation : 0);
    const size_t size = std::strlen(name);
    if (size < sizeof(setup->fault_entry))
    {
        std::memcpy(setup->fault_entry, name, size + 1);
    }
}

/* Copyright (c) 2026 bhgv
 * EN: Prepare each spawned Dis owner using the calling resident's rooted argument frame.
 * RU: Подготовить каждого владельца spawn Dis из укоренённого кадра аргументов вызывающего.
 */


/* EN: Native preparation ledger for a child whose source frame is still owned.
 * RU: Журнал подготовки потомка, исходный кадр ещё во владении создателя. */
typedef struct SpawnPreparation
{
    Prog *parent;    /* Current resident, whose source argument frame stays rooted. */
    Modlink *module; /* Rooted for the duration of private preparation. */
    Inst *entry;     /* Initial program counter captured by the spawn opcode. */
    Prog *initial;   /* Private stack and initial registers, freed by spawn on failure. */
    Prog *storage;   /* Private Prog allocation, transferred only after preparation. */
} SpawnPreparation;


/* EN: Allocate and fill only the child stack and its private process storage.
 * RU: Выделить и заполнить только приватный стек и Prog потомка. */
static int prepare_spawn_storage(void *argument)
{
    SpawnPreparation *request = argument;
    request->storage = calloc(1, sizeof(DVM_RuntimeProcess));
    if (!request->storage)
    {
        error(exNomem);
    }
    request->initial->R.M = request->module;
    request->initial->R.MP = request->module->MP;
    request->initial->R.PC = request->entry;
    newstack(request->initial);
    if (!initialize_process(request->storage, request->parent, request->module, &request->initial->R, 0))
    {
        error("cannot initialize process namespace");
    }
    return 1;
}


/* EN: Prepare child storage in the caller's shared native interval, then publish.
 * parent/module/entry/initial remain borrowed; root module through preparation.
 * On failure restore admission and release the temporary root before raising.
 * Other native guests keep executing; no live register image is restored.
 * RU: Подготовить память потомка в shared-интервале, затем опубликовать.
 * parent/module/entry/initial заимствованы; module укоренён до конца подготовки.
 * При ошибке вернуть допуск и снять временный корень до исключения. Другие гости
 * продолжают исполняться; живые регистры из снимка не восстанавливаются. */
void dvm_runtime_spawn_prepared(Prog *parent, Modlink *module, Inst *entry, Prog *initial)
{
    SpawnPreparation request = {parent, module, entry, initial, NULL};
    if (native_spawn)
    {
        Heap *module_root = D2H(module);
        if (!dvm_runtime_root_add(module_root))
        {
            error(exHeap);
        }
        int shared = dvm_runtime_gc_shared_try_enter();
        if (shared <= 0)
        {
            if (!dvm_runtime_root_remove(module_root))
            {
                abort();
            }
            error("cannot prepare native guest outside exclusive admission");
        }
        int prepared = kprotect(prepare_spawn_storage, &request);
        dvm_runtime_gc_shared_finish();
        if (!dvm_runtime_root_remove(module_root))
        {
            abort();
        }
        if (!prepared)
        {
            dvm_process_environment_destroy(request.storage);
            free(request.storage);
            krethrow();
        }
    }
    else if (!kprotect(prepare_spawn_storage, &request))
    {
        dvm_process_environment_destroy(request.storage);
        free(request.storage);
        krethrow();
    }
    DVM_RuntimeProcess *source = (DVM_RuntimeProcess *)parent;
    if (source && source->remote_call_handoff == 1)
    {
        DVM_RuntimeProcess *child = (DVM_RuntimeProcess *)request.storage;
        child->remote_call_key = source->remote_call_key;
        source->remote_call_key = (DVM_StyxCallerKey){0};
        child->remote_call_group = source->remote_call_group;
        child->remote_call_context = source->remote_call_context;
        child->remote_call_events = source->remote_call_events;
        child->remote_call_reply = source->remote_call_reply;
        child->remote_call_cancel = source->remote_call_cancel;
        child->remote_call_cancel_delivered = 1;
        child->remote_call_handoff = 2;
        source->remote_call_group = NULL;
        source->remote_call_context = NULL;
        source->remote_call_events = NULL;
        source->remote_call_reply = NULL;
        source->remote_call_cancel = NULL;
        source->remote_call_handoff = 0;
    }
    (void)create_process(parent, module, NULL, request.storage, NULL, NULL, NULL);
}

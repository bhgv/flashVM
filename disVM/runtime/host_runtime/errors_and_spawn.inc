/* Copyright (c) 2026 bhgv
 * EN: Owner-local errors, process initialization and native spawn; included once by main.c.
 * RU: Личные ошибки владельцев, создание процессов и native spawn; однократно подключается из main.c.
 */


/* Return the bound native owner's error buffer. Missing environment is a fatal
 * host protocol violation; no shared fallback may hide a foreign owner access.
 * Collector errors must never overwrite mutator text. No allocation/blocking. */
static char *owner_error(void)
{
    if (up && up->env && up->env->errstr)
    {
        return up->env->errstr;
    }
    fprintf(stderr, "disvm: error without a bound native environment\n");
    exit(1);
}


/* Preserve the current host error and unwind through the retained Proc error frames. */
void error(char *message)
{
    if (message != owner_error())
    {
        snprintf(owner_error(), ERRMAX, "%s", message);
    }
    nexterror();
}


/* Propagate the active error to the next enclosing native owner frame. */
void nexterror(void)
{
    if (!up || up->nerr <= 0)
    {
        fprintf(stderr, "disvm: %s\n", owner_error());
        exit(1);
    }
    if (!dvm_native_error_unwind())
    {
        fprintf(stderr, "disvm: native owner cleanup failed before error transfer\n");
        abort();
    }
    dvm_native_error_jump(up->estack[up->nerr], 1);
}


/* Run fallible construction with the real Proc jump-frame discipline. */
int kprotect(int (*callback)(void *), void *argument)
{
    int result;
    if (waserror())
    {
        return 0;
    }
    result = callback(argument);
    poperror();
    return result;
}


/* Re-raise after production cleanup. */
void krethrow(void)
{
    nexterror();
}


/* Save a native error for the retained module loader. */
void kwerrstr(char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vsnprint(owner_error(), ERRMAX, format, arguments);
    va_end(arguments);
}


/* EN: Compatibility no-op; synchronous host work retains the current owner.
 * No arguments/result, admission change, blocking or peer exclusion.
 * RU: Совместимый no-op: синхронная работа сохраняет владельца.
 * Без аргументов/результата, смены допуска, ожидания и исключения других гостей. */
void release(void)
{
}


/* EN: Compatibility no-op on return to the same native owner.
 * No arguments/result, register restore, blocking or peer exclusion.
 * RU: Совместимый no-op при возврате на того же владельца.
 * Без аргументов/результата, восстановления регистров, ожидания и эксклюзива. */
void acquire(void)
{
}


/* EN: Borrow this bound native owner's active Prog, or nil without an owner.
 * No shared queue lookup, blocking or ownership transfer. A returned Prog does
 * not grant access to another owner's heap fields; object guards still apply.
 * RU: Заимствовать Prog текущего владельца либо nil без владельца. Без поиска
 * в общей очереди, ожидания и передачи владения. Результат не разрешает доступ
 * к полям чужой кучи; объектные guards по-прежнему обязательны. */
Prog *currun(void)
{
    return up ? up->prog : nil;
}


/* EN: Publish borrowed process through the synchronized runqueue API.
 * Malformed/duplicate admission raises before modifying queue roots. This
 * publication does not acquire exclusive execution of the managed heap.
 * RU: Опубликовать заимствованный process через синхронизированную очередь.
 * Неверный/повторный допуск вызывает ошибку до изменения корней; публикация
 * не даёт эксклюзивного исполнения управляемой кучи. */
void addrun(Prog *process)
{
    if (!dvm_runqueue_append(process))
    {
        error("invalid runnable process admission");
    }
}


/* Withdraw the TLS guest for a wait or exit without changing its GC root links.
 * state is the retained scheduler reason. A foreign head raises before removal. */
Prog *delrun(int state)
{
    Prog *process = dvm_runqueue_pop_expected(currun(), state);
    if (!process)
    {
        error("invalid runnable process removal");
    }
    if (native_spawn && (state == Psend || state == Precv || state == Palt))
    {
        /* [GC:] EN: Caller still owns the channel registry mutex. Publish all
         * geometry before a peer can claim this waiter; dispatch must not
         * rewrite it until readiness is acquired after completion.
         * RU: Вызывающий ещё держит mutex каналов. Опубликовать геометрию до
         * захвата waiter партнёром; не переписывать её до acquire готовности. */
        process->R = DVM_R;
    }
    return process;
}


/* [GC:] EN: Publish this process's live register image at a dispatch boundary.
 * An acquire-ready sample excludes channel completion readers before writing;
 * a parked owner's image was already published by delrun under the queue mutex.
 * process remains owned by the current native thread; no state is restored.
 * RU: Опубликовать живой снимок process на границе назначения. Acquire готовности
 * исключает чтения завершения канала до записи; parked-снимок уже опубликован
 * delrun под mutex очереди. process принадлежит текущему потоку; без восстановления. */
void dvm_runtime_publish_dispatch_roots(Prog *process)
{
    if (!native_spawn || dvm_runqueue_is_ready(process))
    {
        process->R = DVM_R;
    }
}


/* EN: Dispose borrowed guest's endpoint after producers lose registration.
 * Free the untransferred retirement reserve and owned replies/requests; channel nodes are embedded.
 * Caller protects guest lifetime. No remaining queued allocation survives teardown.
 * RU: Удалить endpoint заимствованного guest после ухода отправителей.
 * Удалить непереданный резерв retirement и владеемые ответы/запросы; узлы каналов встроены.
 * Caller защищает жизнь guest. Память очередей не переживает удаление endpoint. */
static void drop_guest_messages(Prog *guest)
{
    DVM_RuntimeProcess *process = (DVM_RuntimeProcess *)guest;
    free(process->retirement_reply);
    process->retirement_reply = NULL;
    if (process->messages)
    {
        dvm_messages_stop(process->messages);
        DVM_OwnerMessage *message;
        for (int reply = 0; reply < 2; reply++)
        {
            while ((message = dvm_messages_take(process->messages, reply, 0)))
            {
                if (message->kind == DVM_PROG_MESSAGE_CANCEL_WAIT || message->kind == DVM_PROG_MESSAGE_CANCEL_RESULT ||
                    message->kind == DVM_PROG_MESSAGE_CHILD_RETIRED)
                {
                    free(message);
                }
            }
        }
        if (!dvm_messages_unregister(guest_messages, process->messages))
        {
            abort();
        }
        process->messages = NULL;
    }
}


/* EN: Initialize private process from borrowed parent/module/optional initial
 * image. Return one/zero; namespace failure leaves private storage unpublished.
 * RU: Инициализировать приватный process с borrowed parent/module/optional
 * initial image. Один/ноль; отказ namespace не публикует приватную память. */
static int initialize_process(Prog *process, Prog *parent, Modlink *module, const REG *initial, int workspace_imports)
{
    if (!dvm_process_environment_init(process, parent, workspace_imports))
    {
        return 0;
    }
    ((DVM_RuntimeProcess *)process)->parent_pid = parent ? parent->pid : 0;
    ((DVM_RuntimeProcess *)process)->migration_job = parent ? ((DVM_RuntimeProcess *)parent)->migration_job : 0;
    if (parent)
    {
        process->debug_local = parent->debug_local;
        memcpy(((DVM_RuntimeProcess *)process)->local_debug_key, ((DVM_RuntimeProcess *)parent)->local_debug_key,
            sizeof(((DVM_RuntimeProcess *)process)->local_debug_key));
    }
    ((DVM_RuntimeProcess *)process)->script_scope = parent ? ((DVM_RuntimeProcess *)parent)->script_scope : 0;
    process->quanta = scheduler_quantum;
    process->xec = xec;
    process->exval = H;
    if (initial)
    {
        process->R = *initial;
    }
    else
    {
        process->R.M = module;
        process->R.MP = module->MP;
    }
    return 1;
}


/* EN/RU: See migration/ids.h. / См. migration/ids.h. */
int dvm_runtime_last_pid(void)
{
    return __atomic_load_n(&nextpid, __ATOMIC_RELAXED);
}


/* EN: Reserve identity and initialize the private native message endpoint.
 * RU: Зарезервировать PID и подготовить приватный нативный ящик сообщений. */
int dvm_runtime_prepare_resident(Prog *process)
{
    DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)process;
    if (__atomic_load_n(&live, __ATOMIC_RELAXED) == PROCESS_MAX || dvm_runtime_last_pid() == INT_MAX)
    {
        resident->startup_error = "process quota exceeded";
        return 0;
    }
    process->pid = __atomic_add_fetch(&nextpid, 1, __ATOMIC_RELAXED);
    if (!resident->migration_job)
    {
        resident->migration_job = process->pid;
    }
    if (resident->script_scope < 0)
    {
        resident->script_scope = process->pid;
    }
    if (resident->migration_ids && !resident->migration_pid &&
        !(resident->migration_pid = dvm_migration_ids_next(resident->migration_ids)))
    {
        resident->startup_error = "guest PID space exhausted";
        return 0;
    }
    if (native_spawn)
    {
        resident->channel_close.kind = DVM_PROG_MESSAGE_CHANNEL_CLOSE;
        resident->channel_exit.kind = DVM_PROG_MESSAGE_CHANNEL_EXIT;
        resident->channel_cancel.kind = DVM_PROG_MESSAGE_CHANNEL_CANCEL;
        resident->messages = dvm_messages_register(guest_messages, (uintptr_t)process->pid);
        if (!resident->messages)
        {
            resident->startup_error = exNomem;
            return 0;
        }
    }
    __atomic_fetch_add(&live, 1, __ATOMIC_RELAXED);
    return 1;
}


/* EN: Borrow parent/module/registers, consume optional prepared storage, then publish its owner.
 * Optional handoff is adopted privately before publication; no guest instruction executes here.
 * Raise on setup failure after disposing private process; caller owns its initial frame/link.
 * RU: Parent/module/registers borrowed; prepared поглощается, optional handoff принят до publication.
 * При отказе private process освобождается; caller владеет исходным frame/link. */
static Prog *create_process(Prog *parent, Modlink *module, const REG *initial, Prog *prepared, DVM_LaunchHandoff *handoff,
    const DVM_LaunchCompletion *completion, const DVM_RestoredOwner *restored)
{
    Prog *process = prepared;
    if (!process)
    {
        process = calloc(1, sizeof(DVM_RuntimeProcess));
        if (!process)
        {
            error(exNomem);
        }
        if (!initialize_process(process, parent, module, initial, completion && completion->workspace_imports))
        {
            dvm_process_environment_destroy(process);
            free(process);
            error("cannot initialize process namespace");
        }
    }
    DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)process;
    if (handoff)
    {
        process->migration_first = handoff->migration_first;
        resident->migration_job = 0;
        dvm_migration_ids_release(resident->migration_ids);
        resident->migration_ids = NULL;
        if (handoff->migration_script_scope)
        {
            resident->script_scope = -1;
        }
    }
    if (handoff && !dvm_launch_process_adopt(process, handoff))
    {
        dvm_process_environment_destroy(process);
        free(process);
        error("cannot adopt launch handoff");
    }
    if (restored && restored->ids)
    {
        if (!dvm_migration_ids_retain(restored->ids))
        {
            dvm_process_environment_destroy(process);
            free(process);
            error("cannot retain restored guest identities");
        }
        dvm_migration_ids_release(resident->migration_ids);
        resident->migration_ids = restored->ids;
        resident->migration_pid = restored->pid;
    }
    DVM_LaunchFiles *files = restored && restored->files ? restored->files :
        completion ? completion->files : NULL;
    if (files)
    {
        if (!dvm_launch_files_retain(files))
        {
            dvm_process_environment_destroy(process);
            free(process);
            error("cannot retain child descriptor view");
        }
        dvm_launch_files_release(resident->launch_files);
        resident->launch_files = files;
    }
    if (dvm_refcount_retain_u(&D2H(module)->ref) != DVM_REFCOUNT_LIVE)
    {
        dvm_process_environment_destroy(process);
        free(process);
        error(exHeap);
    }
    if (completion)
    {
        resident->local_debug_entry = completion->stop_at_entry;
        if (completion->debug_key)
        {
            process->debug_local = 1;
            memcpy(resident->local_debug_key, completion->debug_key, sizeof(resident->local_debug_key));
            resident->local_debug_entry = 1;
        }
        resident->migration_group = completion->group;
        resident->report_launch_identity = completion->request_identity ?
            completion->request_identity : completion->state;
        if (completion->group)
        {
            process->migration_first = 1;
        }
        resident->report_launch_start = completion->started;
        resident->report_launch_exit = completion->report;
        resident->report_launch_state = completion->state;
    }
    if (native_spawn && (parent || completion))
    {
        __atomic_store_n(&resident->startup_pending, 1, __ATOMIC_RELEASE);
        dvm_runqueue_set_state(process, Pready);
        /* Until registrar publication, the caller's frame still owns the arguments. */
        Heap *module_root = D2H(module);
        if (!dvm_runtime_root_add(module_root))
        {
            dvm_process_environment_destroy(process);
            free(process);
            destroy(module);
            error(exHeap);
        }
        int started = dvm_managed_workers_start_guest(process, completion ? completion->pid : NULL);
        if (!dvm_runtime_root_remove(module_root))
        {
            abort();
        }
        if (!started)
        {
            const char *failure = resident->startup_error;
            if (resident->messages)
            {
                __atomic_fetch_sub(&live, 1, __ATOMIC_RELAXED);
            }
            drop_guest_messages(process);
            dvm_process_environment_destroy(process);
            free(process);
            destroy(module);
            error((char *)(failure ? failure : "cannot create native guest thread"));
        }
    }
    else
    {
        if (!dvm_runtime_prepare_resident(process))
        {
            const char *failure = resident->startup_error;
            dvm_process_environment_destroy(process);
            free(process);
            destroy(module);
            error((char *)failure);
        }
        if (!dvm_launch_process_announce(process))
        {
            __atomic_fetch_sub(&live, 1, __ATOMIC_RELAXED);
            drop_guest_messages(process);
            dvm_process_environment_destroy(process);
            free(process);
            destroy(module);
            error("cannot publish terminal movie announcement");
        }
        dvm_runtime_process_root_add(process);
        if (completion && completion->pid)
        {
            *completion->pid = process->pid;
        }
        addrun(process);
    }
    return process;
}


/* [GC:] EN/RU: See launch/startup_internal.h; no guest instruction executes during construction.
 * См. launch/startup_internal.h; при construction guest instructions не выполняются. */
Prog *dvm_runtime_create_initial(Modlink *link, const REG *initial, DVM_LaunchHandoff *handoff)
{
    return create_process(nil, link, initial, NULL, handoff, NULL, NULL);
}


/* EN: Admit a child with its private launch namespace before publication.
 * RU: Принять потомка с частным пространством запуска до публикации. */
Prog *dvm_runtime_create_hosted_child(Modlink *link, const REG *initial, DVM_LaunchHandoff *handoff,
    const DVM_LaunchCompletion *completion)
{
    return create_process(currun(), link, initial, NULL, handoff, completion, NULL);
}


/* EN: Create one independently gated destination owner, inheriting a restored parent when present.
 * The optional descriptor view is borrowed until this owner takes its own pin.
 * RU: Создать отдельного владельца за шлюзом, наследуя восстановленного родителя при наличии.
 * Необязательная таблица заимствуется, пока владелец не закрепит свою ссылку. */
Prog *dvm_runtime_create_continuation(Prog *parent, const REG *initial, DVM_LaunchHandoff *handoff,
    const DVM_LaunchCompletion *completion, const DVM_RestoredOwner *restored)
{
    return create_process(parent ? parent : currun(), initial->M, initial, NULL, handoff, completion, restored);
}


/* EN: Retained entry for callers without a prepared register image.
 * RU: Вход для вызывающих без подготовленного образа регистров. */
Prog *newprog(Prog *parent, Modlink *module)
{
    return create_process(parent, module, NULL, NULL, NULL, NULL, NULL);
}


#include "spawn_preparation.inc"

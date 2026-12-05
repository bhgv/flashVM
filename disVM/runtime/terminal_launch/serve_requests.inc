/* Copyright (c) 2026 bhgv
 * EN: Resolve persistent launch tickets and their receiving slot configuration.
 * RU: Разрешать билеты постоянного запуска и настройки принимающего слота.
 */


/* EN: Acquire one queued launch and populate the borrowed startup buffer.
 * RU: Принять один запуск из очереди и заполнить заимствованный буфер. */
static int dvm_terminal_prepare_shared_launch(StyxUnibusServer *server, DVM_Provider *root,
    DVM_LaunchHandoff *handoff, unsigned char *arguments, StyxLaunchTicket **ticket)
{
    unsigned char wire[64];
    size_t size;
    int woke;
    *ticket = styxunibusservernextlaunchwake(server, wire, sizeof(wire), &size, &woke);
    if (!*ticket)
    {
        return woke ? DVM_SHARED_LAUNCH_WAKE : 0;
    }
    Startup startup = {.scoped = 1};
    StyxLaunchReceiver receiver = {.tag = DVM_STYX_LAUNCH_TAG, .start_payload = save_startup,
        .state = &startup, .payload_limit = sizeof(startup.bytes)};
    if (!styxterminallaunchrecv(&receiver, 0, wire, size))
    {
        return -1;
    }
    size_t slot = styxunibuslaunchslot(*ticket);
    int committing = slot && launch_programs && slot <= launch_programs->count &&
        launch_programs->stage_only[slot - 1] &&
        (startup_verb(&startup, DVM_MIGRATION_COMMIT) ||
         startup_verb(&startup, DVM_MIGRATION_START) || startup_verb(&startup, DVM_MIGRATION_WAIT));
    if (committing)
    {
        handoff->program_pid = startup.program.pid;
    }
    else if (!dvm_launch_handoff_program(handoff, root, startup.program.pid,
        startup.program.parent_pid, startup.program.hidden_fds))
    {
        return -1;
    }
    memcpy(arguments, startup.bytes, startup.size);
    handoff->arguments = arguments;
    handoff->description.argument_bytes = startup.size;
    return 1;
}
/* EN: Publish cancellation authority when the hosted child owns its thread.
 * RU: Опубликовать возможность отмены после закрепления потока потомка. */
static void start_shared_launch(void *ticket, int pid)
{
    styxunibuslaunchstarted(ticket, pid, dvm_runtime_cancel_hosted_launch);
}


/* EN/RU: See shared_launch.h. / См. shared_launch.h. */
int dvm_terminal_take_shared_launch(DVM_LaunchHandoff *handoff, unsigned char *arguments,
    const char **image, DVM_Provider **provider, DVM_LaunchCompletion *completion, size_t *stage_only,
    const char **display)
{
    *stage_only = 0;
    *display = NULL;
    StyxUnibusServer *server = __atomic_load_n(&launch_server, __ATOMIC_ACQUIRE);
    if (!server)
    {
        return 0;
    }
    handoff->local_role = DVM_ORIGIN_PROVIDER;
    StyxLaunchTicket *ticket = NULL;
    int outcome = dvm_terminal_prepare_shared_launch(server, launch_root, handoff, arguments, &ticket);
    if (!ticket)
    {
        return outcome;
    }
    *completion = (DVM_LaunchCompletion){.report = report_shared_launch, .state = ticket, .started = start_shared_launch};
    *image = launch_image;
    *provider = launch_provider;
    size_t slot = styxunibuslaunchslot(ticket);
    if (slot)
    {
        if (!launch_programs || slot > launch_programs->count)
        {
            return -1;
        }
        const StyxUnibusProgram *entry = &launch_programs->entries[slot - 1];
        if (launch_programs->stage_only[slot - 1])
        {
            *stage_only = slot;
        }
        *provider = entry->image;
        *image = entry->name;
        *display = launch_programs->flashvm[slot - 1];
        snprintf(handoff->description.module, sizeof(handoff->description.module), "%s/%s",
            STYX_LAUNCH_PROGRAMS, entry->name);
        if (!entry->image)
        {
            *provider = styxunibuslaunchimage(server, ticket);
            if (*stage_only)
            {
                return *provider ? outcome : -1;
            }
            char path[STYX_LAUNCH_NAME_LIMIT + sizeof(STYX_LAUNCH_PROGRAMS) + 2];
            snprintf(path, sizeof(path), "/%s/%s", STYX_LAUNCH_PROGRAMS, entry->name);
            DVM_NamespacePlan target;
            if (!*provider || !dvm_namespace_plan(handoff->group, path, &target) ||
                dvm_namespace_mount_provider(handoff->group, &target, *provider, path) != 1)
            {
                return -1;
            }
        }
    }
    else
    {
        strcpy(handoff->description.module, DVM_STYX_LAUNCH_ENTRY);
    }
    return outcome;
}

/* Copyright (c) 2026 bhgv
 * EN: Adopt the locally configured launch from a combined Styx session.
 * RU: Принять настроенный локально запуск из общей сессии Styx.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "raise.h"
#include "kernel.h"
#include "../guest.h"
#include "runtime.h"
#include "../namespace.h"
#include "../native_wait.h"
#include "../loader.h"
#include "../module_adapter.h"
#include "migration/state.h"
#include "runtime_gc.h"
#include "vfsnative_decl.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef DVM_TERMINAL_LAUNCH
#include "terminal_launch/paired_ui.h"
#include "terminal_launch/shared_launch.h"
#define DVM_HOSTED_STAGE_SLOTS 16 /* Same maximum as the named Styx program catalogue. */

/* EN: Each delegated slot stages a code image or a private continuation once.
 * RU: Каждый выданный слот один раз подготавливает образ либо приватное продолжение. */
typedef struct HostedStage
{
    Module *module;
    struct MigrationRestore *continuation; /* Private managed graph held across source retirement. */
    DVM_LaunchHandoff *context; /* Open resources and granted namespace captured at prepare. */
    uint32_t caller;
    int committed; /* Prevent replay once a destination owner exists. */
    int mounted; /* Image mounted once even if pre-publication activation fails. */
} HostedStage;

/* EN/RU: Request-specific owners released by the accept loop. / Владельцы одного запроса. */
typedef struct HostedLaunch
{
    DVM_LaunchHandoff handoff; /* Pending adoption transfers its namespace ownership. */
    DVM_LaunchCompletion completion; /* Owned until transferred to the child or reported. */
    DVM_Provider *provider; /* Borrowed exact image for the standalone listener. */
    const char *image; /* Borrowed host CLI image path. */
    Module *module; /* Owned loader reference, released after publication. */
    HostedStage *stage;
    int action; /* 1 prepares, 2 commits the held context. */
    int original; /* Source mounted runtime publishes its own numbered grants. */
    size_t stage_only; /* One-based slot for an immutable module with no Prog. */
} HostedLaunch;


/* EN: Load and publish the configured program in a new Dis process.
 * RU: Загрузить и опубликовать настроенную программу в новом процессе Dis. */
static int start_hosted(void *state)
{
    HostedLaunch *launch = state;
    launch->module = launch->provider ? dvm_provider_read_launch_image(launch->provider, (char *)launch->image) :
        load((char *)launch->image);
    return launch->module && (launch->stage_only ||
        dvm_runtime_launch_child(launch->module, &launch->handoff, &launch->completion));
}
/* EN: Prepare without a process, or transfer ownership to a new dedicated child.
 * RU: Подготовить без создания процесса либо передать владение новому потомку. */
static int continuation_action(void *state)
{
    HostedLaunch *launch = state;
    HostedStage *stage = launch->stage;
    if (launch->action == 1)
    {
        size_t size;
        const unsigned char *bytes = dvm_module_upload_bytes(launch->provider, &size);
        stage->continuation = bytes ? dvm_migration_prepare(launch->image, bytes, size, launch->handoff.group) : NULL;
        stage->context = calloc(1, sizeof(*stage->context));
        if (!stage->continuation || !stage->context ||
            !dvm_migration_bind_resources(stage->continuation, &launch->handoff, launch->original))
        {
            return 0;
        }
        stage->caller = launch->handoff.program_pid;
        /* EN/RU: Move the exact grant and leave the borrowed control bytes behind.
         * Перенести точную выдачу, оставив заимствованные управляющие байты. */
        *stage->context = launch->handoff;
        stage->context->arguments = NULL;
        stage->context->description.argument_bytes = 0;
        memset(&launch->handoff, 0, sizeof(launch->handoff));
        return 1;
    }
    DVM_LaunchHandoff *context = stage->context;
    if (!stage->mounted)
    {
        char path[sizeof(context->description.module) + 1];
        snprintf(path, sizeof(path), "/%s", context->description.module);
        DVM_Provider *image = dvm_migration_image(stage->continuation);
        DVM_NamespacePlan target;
        stage->mounted = image && dvm_namespace_plan(context->group, path, &target) &&
            dvm_namespace_mount_provider(context->group, &target, image, path) == 1;
        dvm_provider_release(image);
    }
    if (!stage->mounted || !dvm_migration_resume(stage->continuation, context, &launch->completion))
    {
        return 0;
    }
    stage->committed = 1;
    dvm_migration_release(stage->continuation);
    stage->continuation = NULL;
    dvm_launch_handoff_free(stage->context);
    stage->context = NULL;
    return 1;
}


/* EN: Match an entire binary startup command in an explicitly delegated slot.
 * RU: Сопоставить всю бинарную команду в явно выданном слоте. */
static int action_is(const DVM_LaunchHandoff *handoff, const char *verb)
{
    size_t size = strlen(verb);
    return handoff->description.argument_bytes == size && !memcmp(handoff->arguments, verb, size);
}


/* EN: Handle one authorized transfer operation. Commit completion belongs to the new child.
 * RU: Обработать операцию передачи. После commit ответ принадлежит новому потомку. */
static void accept_stage(HostedLaunch *launch, HostedStage *stage)
{
    DVM_LaunchHandoff *handoff = &launch->handoff;
    launch->stage = stage;
    int ok = 0;
    launch->original = action_is(handoff, DVM_MIGRATION_SOURCE);
    if (launch->original || action_is(handoff, DVM_MIGRATION_PREPARE))
    {
        launch->action = 1;
        if (!stage->committed && !stage->module)
        {
            if (stage->continuation)
            {
                ok = stage->caller == handoff->program_pid;
            }
            else if (!(ok = kprotect(continuation_action, launch)))
            {
                dvm_migration_release(stage->continuation);
                stage->continuation = NULL;
                dvm_launch_handoff_free(stage->context);
                stage->context = NULL;
            }
        }
    }
    else if (action_is(handoff, DVM_MIGRATION_COMMIT))
    {
        launch->action = 2;
        if (!stage->committed && stage->continuation && stage->caller == handoff->program_pid &&
            kprotect(continuation_action, launch))
        {
            return;
        }
    }
    else if (!stage->committed && !stage->continuation)
    {
        ok = stage->module != NULL || kprotect(start_hosted, launch);
        if (ok && launch->module)
        {
            stage->module = launch->module;
            launch->module = NULL;
        }
    }
    launch->completion.report(launch->completion.state, !ok);
}


/* EN: Start one hosted child and return whether to keep accepting.
 * RU: Запустить одного потомка и сообщить, продолжать ли принимать запросы. */
static int accept_hosted(HostedStage *staged)
{
    HostedLaunch launch = {0};
    DVM_LaunchHandoff *handoff = &launch.handoff;
    handoff->group = dvm_namespace_copy(dvm_namespace_current_group());
    if (!handoff->group)
    {
        return 0;
    }
    unsigned char arguments[64];
    DVM_VfsWait *wait;
    int released = dvm_vfs_path_enter(&wait);
    int outcome = 0, cancelled = 0;
    if (released >= 0)
    {
        outcome = dvm_terminal_take_shared_launch(handoff, arguments, &launch.image, &launch.provider,
            &launch.completion, &launch.stage_only);
        cancelled = dvm_vfs_wait_end(wait);
        dvm_runtime_gc_native_enter(released);
    }
    if (launch.completion.report)
    {
        if (outcome != 1 || cancelled || launch.stage_only > DVM_HOSTED_STAGE_SLOTS)
        {
            launch.completion.report(launch.completion.state, 1);
        }
        else if (launch.stage_only)
        {
            accept_stage(&launch, &staged[launch.stage_only - 1]);
        }
        else if (!kprotect(start_hosted, &launch))
        {
            launch.completion.report(launch.completion.state, 1);
        }
    }
    if (launch.module)
    {
        unload(launch.module);
    }
    dvm_provider_release(handoff->program);
    dvm_provider_release(handoff->program_parent);
    dvm_provider_release(handoff->program_vfs);
    dvm_provider_release(handoff->program_var);
    if (handoff->release_prepared_files)
    {
        handoff->release_prepared_files(handoff->prepared_files);
    }
    dvm_namespace_release(handoff->group);
    return outcome && !cancelled;
}

/* EN: Release the listener's staged module references, including on unwind.
 * RU: Освободить ссылки подготовленных образов при обычном выходе и исключении. */
static void release_staged(HostedStage *staged)
{
    for (size_t i = 0; i < DVM_HOSTED_STAGE_SLOTS; i++)
    {
        if (staged[i].module)
        {
            unload(staged[i].module);
        }
        dvm_migration_release(staged[i].continuation);
        dvm_launch_handoff_free(staged[i].context);
    }
    free(staged);
}
#endif


/* EN: Keep admitting independent hosted launches until the transport closes.
 * RU: Принимать независимые запуски до закрытия транспорта. */
void Vfsnative_acceptsharedlaunch(void *frame)
{
    (void)frame;
#ifdef DVM_TERMINAL_LAUNCH
    HostedStage *staged = calloc(DVM_HOSTED_STAGE_SLOTS, sizeof(*staged));
    if (!staged)
    {
        error(exNomem);
    }
    if (waserror())
    {
        release_staged(staged);
        nexterror();
    }
    for (;;)
    {
        int progress = dvm_paired_ui_dispatch();
        if (progress < 0)
        {
            error("hosted UniBus channel transport failed");
        }
        if (!progress && !accept_hosted(staged))
        {
            break;
        }
    }
    poperror();
    release_staged(staged);
#endif
}

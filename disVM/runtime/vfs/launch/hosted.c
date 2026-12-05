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
#include "migration/disconnect.h"
#include "migration/state.h"
#include "migration/permit.h"
#include "runtime_gc.h"
#include "vfsnative_decl.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef DVM_TERMINAL_LAUNCH
#include "disvm/unibus_binding.h"
#include "terminal_launch/flashvm_device.h"
#include "terminal_launch/paired_ui.h"
#include "terminal_launch/shared_launch.h"
#include "styxrpc/named_channel.h"
#define DVM_HOSTED_STAGE_SLOTS 16 /* Same maximum as the named Styx program catalogue. */
#define DVM_HOSTED_EXIT_POLL_MS 100UL /* Notice normal last-child retirement during a grace period. */

extern int dvm_runtime_guest_sleep(unsigned long milliseconds); /* Uses native admission and cancellation. */

/* EN/RU: Independent native completion of an admitted group. / Итог запущенной группы. */
typedef struct HostedMove
{
    unsigned refs; /* Listener pin plus the admitted group's callback pin. */
    int result; /* Atomic 0 running, 1 completed, -1 failed. */
    int job; /* Receiver-native job root PID, set before first dispatch. */
} HostedMove;

/* EN: Each delegated slot stages a code image or a private continuation once.
 * RU: Каждый выданный слот один раз подготавливает образ либо приватное продолжение. */
typedef struct HostedStage
{
    Module *module; /* Parsed staged code for the original load-only operation. */
    struct MigrationRestore *continuation; /* Private managed graph held across source retirement. */
    DVM_LaunchHandoff *context; /* Open resources and granted namespace captured at prepare. */
    uint32_t caller; /* Exact delegated source PID. */
    int mounted_source; /* The source published its own scoped reverse view. */
    DVM_MigrationDisconnect disconnect; /* Lifetime chosen with this staged upload. */
    HostedMove *move; /* Listener's pin on a mounted activation result. */
    DVM_LaunchCompletion waiter; /* Optional request waiting for the result. */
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
    const char *display; /* Borrowed receiving slot's fully qualified VFS device path. */
    Module *module; /* Owned loader reference, released after publication. */
    HostedStage *stage;
    int action; /* 1 prepares, 2 commits the held context. */
    int original; /* Source mounted runtime publishes its own numbered grants. */
    DVM_MigrationDisconnect disconnect; /* Policy supplied by the borrowed request. */
    HostedMove *move; /* New mounted activation replies before the guest returns. */
    size_t stage_only; /* One-based slot for an immutable module with no Prog. */
} HostedLaunch;


/* EN: Release one native completion reference without touching the stage or its fids.
 * RU: Снять ссылку завершения без обращения к записи подготовки и её fid. */
static void release_move(HostedMove *move)
{
    if (move && __atomic_fetch_sub(&move->refs, 1, __ATOMIC_ACQ_REL) == 1)
    {
        free(move);
    }
}


/* EN: Publish the whole restored group's exit and wake the listener to reply to its wait request.
 * RU: Опубликовать выход восстановленной группы и разбудить слушателя для ответа. */
static void report_move(void *state, int failed)
{
    HostedMove *move = state;
    __atomic_store_n(&move->result, failed ? -1 : 1, __ATOMIC_RELEASE);
    dvm_terminal_wake_shared_launch();
    release_move(move);
}


/* EN: Remember the exact destination job before any resumed member can run.
 * RU: Запомнить точную задачу получателя до исполнения любого возобновлённого участника. */
static void start_move(void *state, int pid)
{
    ((HostedMove *)state)->job = pid;
}


/* EN: Complete a borrowed stage's outstanding wait exactly once when its result is known.
 * RU: Один раз завершить ожидающий запрос заимствованной записи при известном результате. */
static void report_waiter(HostedStage *stage)
{
    if (!stage->waiter.report)
    {
        return;
    }
    int result = __atomic_load_n(&stage->move->result, __ATOMIC_ACQUIRE);
    if (result)
    {
        DVM_LaunchCompletion waiter = stage->waiter;
        stage->waiter = (DVM_LaunchCompletion){0};
        waiter.report(waiter.state, result < 0);
    }
}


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
        stage->mounted_source = launch->original;
        stage->disconnect = launch->disconnect;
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
    DVM_LaunchCompletion completion = launch->completion;
    if (launch->move)
    {
        completion = (DVM_LaunchCompletion){.report = report_move, .state = launch->move, .started = start_move};
    }
    if (!stage->mounted || !dvm_migration_resume(stage->continuation, context, &completion))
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
    launch->original = dvm_migration_source_policy(handoff->arguments, handoff->description.argument_bytes,
        &launch->disconnect);
    if (launch->original || action_is(handoff, DVM_MIGRATION_PREPARE))
    {
        launch->action = 1;
        if (!stage->committed && !stage->module)
        {
            if (stage->continuation)
            {
                ok = stage->caller == handoff->program_pid && stage->mounted_source == launch->original &&
                    stage->disconnect.stop == launch->disconnect.stop &&
                    stage->disconnect.seconds == launch->disconnect.seconds;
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
    else if (action_is(handoff, DVM_MIGRATION_START))
    {
        if (stage->mounted_source && stage->caller == handoff->program_pid)
        {
            ok = stage->committed && stage->move;
            if (!stage->committed && stage->continuation && dvm_migration_permit_claim(stage->context->program) &&
                (launch->move = calloc(1, sizeof(*launch->move))))
            {
                launch->move->refs = 2;
                launch->action = 2;
                ok = kprotect(continuation_action, launch);
                if (ok)
                {
                    stage->move = launch->move;
                }
                else
                {
                    release_move(launch->move);
                    release_move(launch->move);
                    dvm_migration_release(stage->continuation);
                    dvm_launch_handoff_free(stage->context);
                    stage->continuation = NULL;
                    stage->context = NULL;
                }
            }
        }
    }
    else if (action_is(handoff, DVM_MIGRATION_WAIT))
    {
        if (stage->move && stage->caller == handoff->program_pid && !stage->waiter.report)
        {
            stage->waiter = launch->completion;
            report_waiter(stage);
            return;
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


#include "hosted_display.inc"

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
            &launch.completion, &launch.stage_only, &launch.display);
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
        else if (!launch_hosted_program(&launch))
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
    unibusrelease(handoff->unibus);
    if (handoff->release_prepared_files)
    {
        handoff->release_prepared_files(handoff->prepared_files);
    }
    dvm_namespace_release(handoff->group);
    return outcome && !cancelled;
}

/* EN: Release every staged image and reply fid before the native upload scope is retired.
 * RU: Освободить подготовленные образы и fid ответов до снятия нативной области загрузок. */
static void release_requests(HostedStage *staged)
{
    for (size_t i = 0; i < DVM_HOSTED_STAGE_SLOTS; i++)
    {
        if (staged[i].module)
        {
            unload(staged[i].module);
            staged[i].module = NULL;
        }
        dvm_migration_release(staged[i].continuation);
        dvm_launch_handoff_free(staged[i].context);
        staged[i].continuation = NULL;
        staged[i].context = NULL;
        if (staged[i].waiter.report)
        {
            staged[i].waiter.report(staged[i].waiter.state, 1);
            staged[i].waiter = (DVM_LaunchCompletion){0};
        }
    }
}


/* EN: Consume the listener's staging array and its remaining native completion references.
 * RU: Поглотить массив записей приёмника и оставшиеся ссылки нативных завершений. */
static void release_staged(HostedStage *staged)
{
    release_requests(staged);
    for (size_t i = 0; i < DVM_HOSTED_STAGE_SLOTS; i++)
    {
        release_move(staged[i].move);
    }
    free(staged);
}


/* EN: Read the receiving VM's monotonic clock in milliseconds. Zero indicates unavailable.
 * RU: Прочитать монотонные часы получателя в миллисекундах. Ноль означает отказ. */
static uint64_t disconnect_clock(void)
{
    struct timespec time;
    return clock_gettime(CLOCK_MONOTONIC, &time) ? 0 :
        (uint64_t)time.tv_sec * 1000U + (uint64_t)time.tv_nsec / 1000000U + 1U;
}


/* EN: Hold the native listener only for explicitly timed jobs. A second registry scan
 * covers children a concurrent spawn had not yet published on the first stop request.
 * RU: Держать приёмник только ради явно заданных таймеров. Повторный обход захватывает
 * потомков, которых параллельный spawn ещё не опубликовал при первом запросе выхода. */
static void finish_disconnected(HostedStage *staged, uint64_t since)
{
    for (;;)
    {
        uint64_t now = disconnect_clock();
        uint64_t elapsed = now && since ? now - since : UINT64_MAX;
        unsigned long pause = DVM_HOSTED_EXIT_POLL_MS;
        int pending = 0;
        for (size_t i = 0; i < DVM_HOSTED_STAGE_SLOTS; i++)
        {
            HostedStage *stage = &staged[i];
            if (!stage->move || !stage->disconnect.stop || !stage->move->job)
            {
                continue;
            }
            uint64_t delay = (uint64_t)stage->disconnect.seconds * 1000U;
            if (!dvm_runtime_migration_job_live(stage->move->job, elapsed >= delay))
            {
                stage->move->job = 0;
                continue;
            }
            pending = 1;
            if (delay > elapsed && delay - elapsed < pause)
            {
                pause = (unsigned long)(delay - elapsed);
            }
        }
        if (!pending || dvm_runtime_guest_sleep(pause) != 1)
        {
            return;
        }
    }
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
        for (size_t i = 0; i < DVM_HOSTED_STAGE_SLOTS; i++)
        {
            report_waiter(&staged[i]);
        }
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
    uint64_t since = disconnect_clock();
    release_requests(staged);
    if (dvm_terminal_retire_shared_launch())
    {
        finish_disconnected(staged, since);
    }
    poperror();
    release_staged(staged);
#endif
}

/* Copyright (c) 2026 bhgv
 * EN: Install host-selected native services in an independent AS task.
 * RU: Установка выбранных хостом служб в отдельной задаче AS.
 */
#ifndef FVM_STANDARD_ASYNC_WORKER_H
#define FVM_STANDARD_ASYNC_WORKER_H
#include "flashvm/worker.h"
#include "flashvm/execution_mode.h"
#include "flashvm/avm2_api_profile.h"
#include "../core/debug_origin.h"

#define FVM_ASYNC_MAX_TASKS 32U /* Concurrent OS workers per context, including resident pane workers. */
#define FVM_ASYNC_FAULT_ENTRY 256U /* Counted space including the terminator of a diagnostic entry label. */

#ifdef __cplusplus
extern "C" {
#endif

struct FVM_WorkerRecordCodec; /* Optional codec for session-backed worker values. */
struct FVM_WorkerValue; /* Detached object returned by a worker. */
struct FVM_DebugSourceSet; /* Native SWD catalog independent of the launching VM heap. */


/* EN: Report an escaped script failure on its worker thread. Borrow context
 * and its copied crash report during the call. identity identifies the worker VM.
 * entry is a borrowed label from the launch site, or an empty string.
 * RU: Сообщить о вышедшей из скрипта ошибке в рабочем потоке. Контекст и копия
 * стека доступны на время вызова. identity опознаёт VM рабочего потока.
 * entry — заимствованное имя в месте запуска либо пустая строка. */
typedef void (*FVM_AsyncFaultReporter)(FVM_Context *context, unsigned long identity, const char *entry);


/* EN: Native-only setup copied before the task starts. Never stores AS values.
 * RU: Нативная настройка, копируемая перед запуском. Значений AS не содержит. */
typedef struct FVM_AsyncWorkerSetup
{
    FVM_Result (*install)(FVM_Context *, void *); /* Runs before deserialization in the worker. */
    void *state;                                 /* Borrowed native state, independent of the owner heap. */
    void (*notify)(void *);                      /* Optional nonblocking host wake on completion. */
    struct FVM_AsyncCapture *capture; /* Private publication state, borrowed until join. */
    FVM_ExecutionMode mode;          /* Owner's copied execution policy at script launch. */
    unsigned int movie_version;      /* Active SWF language profile, or zero for a raw context. */
    FVM_AVM2ApiProfile api_profile;   /* EN: Native-name selection. RU: Выбор профиля имён. */
    void *input_holds;               /* Retained local input handles until the worker joins. */
    void *program;                   /* Optional detached code and input owned by this launch. */
    void (*release_program)(void *); /* Retire program on the owner after join or launch failure. */
    struct FVM_WorkerValue **object_result; /* Worker writes once. Owner reads only after completion. */
    int discard_result;              /* Statement launches keep effects and discard the return value. */
    FVM_DebugOrigin entry_origin;   /* Native provenance of this launch, outside serialized AS values. */
    const struct FVM_WorkerRecordCodec *record_codec; /* Static codec supplied by the session host. */
    FVM_AsyncFaultReporter report_fault; /* Optional host diagnostic, inherited by future script tasks. */
    struct FVM_DebugSourceSet *fault_sources; /* Retained by this task until the worker has joined. */
    char fault_entry[FVM_ASYNC_FAULT_ENTRY]; /* Copied launch binding for a nameless callback. */
} FVM_AsyncWorkerSetup;


/* EN: Copy setup for future script tasks on this owner. Host keeps setup.state
 * valid and thread-safe until owner teardown joins its tasks.
 * RU: Скопировать настройку для будущих задач владельца. Хост удерживает
 * потокобезопасный setup.state до завершения задач при закрытии владельца. */
void fvm_async_worker_setup(FVM_Context *owner, const FVM_AsyncWorkerSetup *setup);


/* EN: Select the reporter for future tasks on the idle owner. NULL disables
 * diagnostics. The callback remains callable by existing workers until join.
 * RU: Выбрать обработчик будущих задач у бездействующего владельца. NULL
 * выключает диагностику. Действующие задачи могут вызвать обработчик до join. */
void fvm_async_worker_fault_reporter(FVM_Context *owner, FVM_AsyncFaultReporter reporter);


/* EN: Install the common standard library and inherited host services on a fresh worker.
 * RU: Установить общую библиотеку и унаследованные службы хоста в новом потоке. */
FVM_Result fvm_async_worker_context(FVM_Context *context, const FVM_AsyncWorkerSetup *setup);

/* EN: Read accepted binding changes or publish current owner changes at a safe point.
 * RU: Прочитать число принятых изменений или выдать изменения владельца в безопасной точке. */
unsigned long fvm_async_owner_revision(const FVM_Context *owner);
FVM_Result fvm_async_owner_publish(FVM_Context *owner);

/* EN: Test whether a published value or completion can be received by this owner turn.
 * RU: Проверить, может ли владелец принять опубликованное значение или завершение. */
int fvm_async_owner_ready(const FVM_Context *owner);


/* EN: Start from a copied AVM1 call. Borrow setup (if set) until the worker
 * finishes; the worker calls install in its own context before executing.
 * RU: Запустить копию вызова AVM1. Заимствовать setup до конца работы.
 * Поток вызывает install в своём контексте до исполнения. */
FVM_Result fvm_worker_run_prepared(FVM_Context *owner, const FVM_Config *config,
    FVM_Object *function, unsigned int count, const FVM_Value *args, FVM_AsyncWorkerSetup *setup,
    FVM_Worker **out);

#ifdef __cplusplus
}
#endif
#endif

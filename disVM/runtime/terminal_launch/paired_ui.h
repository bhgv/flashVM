/* Copyright (c) 2026 bhgv
 * EN: Mounted job's live Unibus channel pump on the runtime controller.
 * RU: Обслуживание живых каналов Unibus смонтированного задания у контроллера.
 */
#ifndef DVM_PAIRED_UI_H
#define DVM_PAIRED_UI_H
#include "vfs/namespace.h"
#include "vfs/provider.h"

struct StyxClient;
struct UnibusBinding;
struct Channel;
struct Prog;
struct DVM_LaunchHandoff;
struct DvmPairedRelay;
typedef struct PairedUi PairedUi; /* Owned native reference to a prepared destination binding. */


/* EN: Exact presentation state available while the job's frozen owners hold their gates.
 * RU: Состояние предъявления, доступное при удержанных шлюзах остановленной задачи. */
typedef struct DvmPairedCut
{
    struct DvmPairedRelay *relay; /* Borrowed through the staged file provider. */
    struct Channel *input; /* Borrowed input channel rooted by the original adapter. */
    struct Channel *output; /* Borrowed output channel rooted by the original adapter. */
    char document[DVM_NS_PATH_LIMIT]; /* Copied application startup path. */
    int fresh; /* New-document selection of that same startup. */
} DvmPairedCut;

/* EN: Begin the single mounted runtime session and return its owned launch binding.
 * RU: Начать сессию смонтированного runtime и вернуть собственную привязку запуска. */
struct UnibusBinding *dvm_paired_ui_begin(struct StyxClient *client, const char *document, int fresh);

/* EN: Register a hosted binding, retaining device and moving its open claim into the binding.
 * RU: Зарегистрировать привязку принятой задачи, удержать device и перенести открытый захват. */
struct UnibusBinding *dvm_paired_ui_device(DVM_Provider *device, DVM_VfsHandle *claim);

/* EN: Unregister after the managed controller has finished. Consume the launch binding.
 * RU: Снять регистрацию после завершения контроллера. Освободить привязку запуска. */
void dvm_paired_ui_end(struct UnibusBinding *binding);

/* EN: Report the mounted job's attached port, including deferred detach work.
 * RU: Сообщить, подключён ли порт задания, включая отложенное отсоединение. */
int dvm_paired_ui_active(void);

/* EN: Wake the controller or hosted listener for a port whose runtime is still active.
 * RU: Разбудить контроллер или принимающего владельца порта, пока runtime работает. */
void dvm_paired_ui_wake(void);

/* EN: Deliver ready frames. Return progress as 1, idle as 0 and failure as -1. Controller only.
 * RU: Доставить готовые кадры. Прогресс 1, без работы 0, ошибка -1. Только контроллер. */
int dvm_paired_ui_dispatch(void);

/* EN: Close retained channel roots before the controller leaves the managed runtime.
 * RU: Освободить удерживаемые корни каналов до выхода контроллера из managed runtime. */
void dvm_paired_ui_finish(void);


/* EN: Check whether an attached local port has a separate migration route.
 * RU: Проверить отдельный маршрут переноса для подключённого местного порта. */
int dvm_paired_ui_migration_allowed(void);


/* EN: Pause the old adapter's managed delivery during capture. Borrow owner under its
 * gate. Set cut and an owned provider on success, or return a constant refusal.
 * RU: Приостановить доставку старого адаптера во время снимка. Владелец под шлюзом.
 * Вернуть cut и свой провайдер при успехе либо постоянную причину отказа. */
const char *dvm_paired_ui_capture(const struct Prog *owner, DvmPairedCut *cut, DVM_Provider **provider);


/* EN: Prepare the restored adapter from the exact scoped program provider, outside heap admission.
 * RU: Подготовить восстановленный адаптер из точной выдачи программы вне допуска к куче. */
PairedUi *dvm_paired_ui_prepare(DVM_Provider *program, const char *document, int fresh);


/* EN: Stage the held channels and retain the binding in handoff. Requires managed admission.
 * RU: Удержать каналы и привязку в handoff. Требуется допуск к куче. */
int dvm_paired_ui_stage(PairedUi *, struct Channel *input, struct Channel *output, struct DVM_LaunchHandoff *);


/* EN: Publish the prepared port for the new resident, or clear its staged roots on failure.
 * RU: Опубликовать подготовленный порт нового резидента либо освободить корни при отказе. */
void dvm_paired_ui_commit(PairedUi *, int pid);


/* EN: Consume the preparation reference. Discard any still-private native state.
 * RU: Освободить ссылку подготовки и оставшееся приватное нативное состояние. */
void dvm_paired_ui_discard(PairedUi *);

#endif

/* FlashVM: Interpreter state, object lifetimes and shared runtime helpers: transfer resource.
 * File: src/core/transfer_resource.hpp.
 */

#ifndef FVM_TRANSFER_RESOURCE_HPP
/* Define FVM TRANSFER RESOURCE HPP constant or compilation switch. */
#define FVM_TRANSFER_RESOURCE_HPP
#include "runtime.hpp"

/* These tokens are scoped to one retained in-process packet, never durable IDs. */


struct FVM_GraphSlotReader;
namespace fvm_avm2
{
struct WorkerGraphCapture;
struct WorkerGraphRestore;
class WorkerPlanLookup;
}

/* EN/RU: Select the in-process capability table / Выбрать таблицу ресурсов процесса. */
bool fvm_transfer_uses_local_resource(FVM_Context *, FVM_Object *);

/* EN: Serialize a worker entry using a retained local capability table. Receive
 * the table in holds and release it after worker join, or after a failed launch.
 * RU: Снять граф входа потока с таблицей ресурсов процесса. Освободить holds
 * после join или при ошибке запуска. */
FVM_Result fvm_worker_input_write(FVM_Context *, const FVM_Value *, unsigned char **,
    size_t *, const FVM_GraphSlotReader *, void **holds, bool use_session = true,
    const fvm_avm2::WorkerGraphCapture *arrays = 0);

/* EN/RU: Borrow holds while restoring / Заимствовать holds при восстановлении. */
FVM_Result fvm_worker_input_read(FVM_Context *, const unsigned char *, size_t, void *holds, FVM_Value *,
    const fvm_avm2::WorkerGraphRestore *arrays = 0);

/* EN/RU: Release holds, including NULL / Освободить holds, включая NULL. */
void fvm_worker_input_free(void *holds);


/* [GC:] EN: Keep an explicit Ref in the active worker graph's private lease table.
 * RU: Удержать явную Ref в закрытой таблице аренд графа потока. */
FVM_Result fvm_transfer_capture_worker_ref(FVM_Context *context, FVM_Object *ref, unsigned long *token);


/* [GC:] EN: Restore one Ref using the retained worker table and its slot token.
 * RU: Восстановить Ref из удерживаемой таблицы потока по индексу token. */
FVM_Result fvm_transfer_restore_worker_ref(FVM_Context *context, unsigned long token, FVM_Object **out);

/* Capture transfer resource. */
FVM_Result fvm_transfer_capture_resource(FVM_Context *, FVM_Object *, unsigned long *);


/* Restore transfer resource. */
FVM_Result fvm_transfer_restore_resource(FVM_Context *, unsigned long, unsigned long, FVM_Object **);
/* EN: Owned one-shot UniBus record and its retained native capabilities.
 * RU: Принадлежащая вызову S-запись UniBus и удерживаемые нативные ресурсы. */
struct FVM_WorkerRecord;

/* EN: Exchange a one-shot record on the worker's channel service.
 * RU: Обменяться одноразовой записью через службу каналов рабочего потока. */
struct FVM_WorkerRecordCodec
{
    FVM_Result (*publish)(FVM_Context *, const FVM_Value *, const unsigned char *, size_t,
        void **);       /* Frame a borrowed snapshot, or encode the value if absent. Own enrollment on success. */
    FVM_Result (*take)(FVM_Context *, void *, unsigned char **, size_t *); /* Return a consumed record for free. */
    FVM_Result (*decode)(FVM_Context *, const unsigned char *, size_t,
        FVM_Value *);   /* Borrow bytes and attach the receiver's own references. */
    void (*release)(void *); /* Retire the enrollment without entering either VM. */
};

/* EN: Snapshot value into a detached record. Assign out only on success.
 * RU: Снять снимок value в отдельную запись. Менять out только при успехе. */
FVM_Result fvm_worker_record_write(FVM_Context *, const FVM_Value *, FVM_WorkerRecord **out);


/* EN: Read a complete record in the receiver. A live reference needs its issuing session.
 * RU: Прочитать полную запись у получателя. Живой ссылке нужна сессия её владельца. */
FVM_Result fvm_worker_record_read(FVM_Context *, const FVM_WorkerRecord *, FVM_Value *out);


/* EN: Release a detached record and its capability holds. NULL is accepted.
 * RU: Освободить запись и удержания её ресурсов. Допускается NULL. */
void fvm_worker_record_free(FVM_WorkerRecord *);


struct FVM_AVM2Movie; /* Verified origin domain for local authored Array results. */
struct FVM_WorkerValue; /* Detached graph, local cell lease or session-backed reference. */


/* [GC:] EN: Copy value in the sending context. Output belongs to its caller.
 * An explicit Ref retains a local cell or uses the named-cell codec when
 * use_session permits the installed route to outlive the sender. A supplied
 * source preserves class identities in a private local result packet.
 * RU: Скопировать value в контексте отправителя. Результат принадлежит вызывающему.
 * Явная Ref удерживает локальную ячейку или использует кодек именованных
 * ячеек, если use_session разрешает маршрут с достаточным сроком жизни.
 * При source пакет сохраняет идентичности классов в локальном результате. */
FVM_Result fvm_worker_value_write(FVM_Context *context, const FVM_Value *value,
    FVM_WorkerValue **out, bool use_session = true, const FVM_AVM2Movie *source = 0,
    const fvm_avm2::WorkerPlanLookup *plans = 0, class FVM_ExecutionWorkScope *return_work = 0);


/* [GC:] EN: Check one rooted implicit slot using detached graph rules and no exports.
 * RU: Проверить удерживаемый неявный слот по правилам графа без экспорта. */
FVM_Result fvm_worker_value_probe(FVM_Context *context, const FVM_Value &value, class FVM_ExecutionWorkScope &work,
    const fvm_avm2::WorkerGraphCapture *arrays = 0, const FVM_GraphSlotReader *slots = 0);


/* [GC:] EN: Read once in the receiving context, then release the record.
 * Session failures can raise an exception in the receiver. target is the
 * rooted launch domain when the result contains authored Arrays.
 * RU: Прочитать один раз в контексте получателя, затем освободить запись.
 * Ошибка сессии может вызвать исключение у получателя. target — удерживаемый
 * домен запуска, когда результат содержит авторские Array. */
FVM_Result fvm_worker_value_read(FVM_Context *context, const FVM_WorkerValue *record, FVM_Value *out,
                                 FVM_AVM2Movie *target = 0, const fvm_avm2::WorkerPlanLookup *plans = 0);


/* EN: Free the graph or release its cell lease. Null is accepted.
 * RU: Освободить граф либо аренду ячейки. Допускается null. */
void fvm_worker_value_free(FVM_WorkerValue *record);

#endif

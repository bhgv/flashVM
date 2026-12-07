/* FlashVM: Interpreter state, object lifetimes and shared runtime helpers: transfer resource.
 * File: src/core/transfer_resource.hpp.
 */

#ifndef FVM_TRANSFER_RESOURCE_HPP
/* Define FVM TRANSFER RESOURCE HPP constant or compilation switch. */
#define FVM_TRANSFER_RESOURCE_HPP
#include "runtime.hpp"

/* These tokens are scoped to one retained in-process packet, never durable IDs. */


/* Capture transfer resource. */
FVM_Result fvm_transfer_capture_resource(FVM_Context *, FVM_Object *, unsigned long *);


/* Restore transfer resource. */
FVM_Result fvm_transfer_restore_resource(FVM_Context *, unsigned long, unsigned long, FVM_Object **);
/* EN: Owned one-shot UniBus record and its retained native capabilities.
 * RU: Принадлежащая вызову S-запись UniBus и удерживаемые нативные ресурсы. */
struct FVM_WorkerRecord;


/* EN: Snapshot value into a detached record. Assign out only on success.
 * RU: Снять снимок value в отдельную запись. Менять out только при успехе. */
FVM_Result fvm_worker_record_write(FVM_Context *, const FVM_Value *, FVM_WorkerRecord **out);


/* EN: Read a complete record into the receiving context, independently of any session.
 * RU: Прочитать полную запись в контексте получателя независимо от сессии. */
FVM_Result fvm_worker_record_read(FVM_Context *, const FVM_WorkerRecord *, FVM_Value *out);


/* EN: Release a detached record and its capability holds. NULL is accepted.
 * RU: Освободить запись и удержания её ресурсов. Допускается NULL. */
void fvm_worker_record_free(FVM_WorkerRecord *);

#endif

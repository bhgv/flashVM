/* Copyright (c) 2026 bhgv
 * EN: Common public path admission for the hosted client.
 * RU: Общий допуск публичных путей хостового клиента.
 */
#ifndef STYXRPC_VFS_CLIENT_INTERNAL_H
#define STYXRPC_VFS_CLIENT_INTERNAL_H
#include "styxrpc/vfs_client.h"
#include "client.h"


/* EN: Hold the borrowed caller hook for one synchronous multi-stage operation.
 * RU: Удерживать заимствованный колбэк одного синхронного многошагового вызова. */
typedef struct StyxRpcVfsWait
{
    StyxRpcVfsStop stop; /* Optional native callback sampled on the calling thread. */
    void *state;        /* Borrowed callback argument. */
    int stopped;        /* Sticky observation of the caller's stop. */
} StyxRpcVfsWait;


/* EN: Sample the borrowed wait on the owner. Return one once stop is observed.
 * RU: Проверить заимствованный wait у владельца. Вернуть единицу после остановки. */
int styxrpc_vfs_control_poll(void *state);


/* EN: Before a wire stage, sample wait and optionally return an owned polling
 * token in token. Serial transport only samples before submission.
 * RU: Перед обменом проверить wait и выдать в token собственный токен опроса,
 * если доступен мультиплексор. Последовательный транспорт проверяется до отправки. */
StyxRpcIoOutcome styxrpc_vfs_control_begin(StyxRpcVfsWait *wait, int multiplexed, StyxCancel **token);


/* EN: Consume optional token and classify the copied result. Use rejected on
 * ordinary failure. For mutating requests preserve uncertainty over cancellation.
 * RU: Поглотить token и разобрать копию result. При отказе выдать rejected.
 * Для изменений сохранять неопределённость даже при отмене. */
StyxRpcIoOutcome styxrpc_vfs_control_end(StyxRpcVfsWait *wait, StyxCancel *token,
    const StyxTransfer *result, int mutating, StyxRpcIoOutcome rejected);


/* EN: Walk a validated wire path, borrowing session and wait. Set out to an
 * owned unopened fid on success, with caller responsible for retirement.
 * RU: Пройти проверенный путь, заимствуя session и wait. При успехе передать
 * в out собственный неоткрытый fid, который закрывает вызывающий. */
StyxRpcIoOutcome styxrpc_vfs_control_walk(StyxClient *session, const char *path,
    StyxRpcVfsWait *wait, StyxFid **out);


/* EN: Like control_walk, confined to the borrowed unopened base fid.
 * RU: Как control_walk, относительно заимствованного неоткрытого fid base. */
StyxRpcIoOutcome styxrpc_vfs_control_walk_from(StyxFid *base, const char *path,
    StyxRpcVfsWait *wait, StyxFid **out);


/* EN: Consume a temporary fid. Wait for clunk while the caller is live and
 * switch to independent retirement if its wait is cancelled. NULL is harmless.
 * RU: Поглотить временный fid. Ждать clunk до отмены вызывающего, затем
 * освободить fid независимо. NULL допустим. */
void styxrpc_vfs_control_close(StyxFid *fid, StyxRpcVfsWait *wait);


/* EN: Read metadata from the borrowed fid under wait. Publish meta on success
 * only. On definite failure the caller chooses rejected.
 * RU: Прочитать метаданные заимствованного fid с wait. Выдать meta только при
 * успехе. Код определённого отказа задаёт вызывающий в rejected. */
StyxRpcIoOutcome styxrpc_vfs_control_stat(StyxFid *fid, StyxMeta *meta,
    StyxRpcVfsWait *wait, StyxRpcIoOutcome rejected);


/* EN: Open the borrowed fid in mode under wait; on failure callers retire it.
 * RU: Открыть заимствованный fid с mode и wait. При отказе его закрывает вызывающий. */
StyxRpcIoOutcome styxrpc_vfs_control_open(StyxFid *fid, StyxRpcFileMode mode, StyxRpcVfsWait *wait);



/* EN: Check a nonempty relative path outside reserved service components.
 * RU: Проверить непустой относительный путь вне служебных компонентов. */
int styxrpc_vfs_visible_path(const char *path);
/* EN: Open a protocol-selected service path from the attached root.
 * RU: Открыть выбранный протоколом служебный путь от корня подключения. */
StyxRpcIoOutcome styxrpc_vfs_exchange_open(struct StyxClient *session, const char *path,
    StyxRpcFileMode mode, StyxRpcVfsFile **file);
/* EN: Borrow session/path/wait and publish one owned directory fid on success.
 * Empty path selects the attached root.
 * RU: Заимствовать session/path/wait и выдать свой fid каталога при успехе.
 * Пустой путь выбирает корень подключения. */
StyxRpcIoOutcome styxrpc_vfs_open_directory_fid(StyxClient *session, const char *path,
    StyxRpcVfsWait *wait, StyxFid **out);

/* EN: Open a validated .var leaf with read or read/write access, borrowing
 * session and wait. Transfer the opened fid in out only on success.
 * RU: Открыть проверенный файл .var на чтение либо чтение и запись.
 * Заимствовать session и wait. Передать открытый fid только при успехе. */
StyxRpcIoOutcome styxrpc_vfs_open_variable_fid(StyxClient *session, const char *path,
    int writable, StyxRpcVfsWait *wait, StyxFid **out);


/* EN: Open the live path and issue the current typed identity. A nonzero
 * ref->node requires the exact original publication. Change ref only on success.
 * RU: Открыть живой путь и выдать текущую типизированную идентичность. При
 * ненулевом ref->node проверить исходную публикацию. Изменить ref только при успехе. */
struct StyxRpcModuleRef;
StyxRpcIoOutcome styxrpc_module_ref_pin(StyxClient *issuer, struct StyxRpcModuleRef *ref,
    StyxRpcVfsFile **out, StyxRpcVfsWait *wait);


/* EN/RU: Identify hidden metadata. / Определить скрытые метаданные. */
int styxrpc_vfs_service_meta(const StyxMeta *);

/* EN/RU: Map a native transfer outcome. / Сопоставить результат передачи. */
StyxRpcIoOutcome styxrpc_vfs_transfer_outcome(const StyxTransfer *, size_t);


/* EN: Transfer one complete, encoded Int32 on the borrowed exact file at offset zero.
 * bytes has four readable or writable bytes. Publish read output only on success.
 * RU: Передать один кодированный Int32 на заимствованном точном файле с нуля.
 * bytes содержит четыре байта. Выдать результат чтения только при успехе. */
StyxRpcIoOutcome styxrpc_vfs_int_read_bytes_until(StyxRpcVfsFile *file, void *bytes, StyxRpcVfsStop stop, void *state);
StyxRpcIoOutcome styxrpc_vfs_int_write_bytes_until(StyxRpcVfsFile *file, const void *bytes, StyxRpcVfsStop stop, void *state);


/* EN: Write borrowed bytes with confirmed count in used. A cancelled in-flight
 * write retains an uncertain outcome when the peer may have accepted it.
 * RU: Записать заимствованные байты с подтверждённой длиной в used.
 * При отмене отправленной записи сохранить неопределённость принятия. */
StyxRpcIoOutcome styxrpc_vfs_effect_write(StyxRpcVfsFile *file, uint64_t offset, const void *bytes,
    size_t size, size_t *used, StyxRpcVfsStop stop, void *state);


#endif

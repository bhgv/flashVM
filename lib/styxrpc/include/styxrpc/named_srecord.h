/* Copyright (c) 2026 bhgv
 * EN: Unified S-record profile for named Styx channels.
 * RU: Профиль единой S-записи для именованных каналов Styx.
 */
#ifndef STYXRPC_NAMED_SRECORD_H
#define STYXRPC_NAMED_SRECORD_H
#include "styxrpc/named_channel.h"
#include "flashvm/sunified.h"

#define STYXRPC_SRECORD_BYTES 12U   /* Opaque SRecordData body. */
#define STYXRPC_SRECORD_SEQUENCE 13U /* Adjacent complete S-records, in order. */
#define STYXRPC_SRECORD_DEPTH 32U  /* Maximum declared sequence nesting depth. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Open an S-record channel with 0..8 slots; all participants agree on
 * profile and capacity. Success transfers an owned fid to out.
 * RU: Открыть канал S-записей с 0..8 слотами. Участники согласуют профиль
 * и ёмкость. При успехе out получает собственный fid. */
StyxRpcIoOutcome styxrpc_named_open_srecord_until(struct StyxClient *session, const char *path,
    unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);


/* EN: Check one whole named S-record and schema-declared sequences within its
 * transport limits. View borrows frame. Unknown nonzero tags are opaque.
 * RU: Проверить целую запись и объявленные схемой последовательности с учётом
 * лимитов канала. View заимствует frame. Неизвестные ненулевые теги непрозрачны. */
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view);


/* EN: Resolve a built-in named channel schema. A NULL result denotes an unknown tag.
 * RU: Получить имя встроенной схемы канала. NULL означает неизвестный тег. */
const char *styxrpc_named_srecord_name(unsigned long tag);

#ifdef __cplusplus
}
#endif
#endif

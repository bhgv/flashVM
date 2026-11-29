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
#define STYXRPC_SRECORD_VECTOR 14U   /* One or more complete typed field records. */
#define STYXRPC_SRECORD_STRUCTURE 15U /* Graph then alternating path/reference records. */
#define STYXRPC_SRECORD_PATH 16U     /* Token-free typed path in a Structure. */
#define STYXRPC_SRECORD_NESTED_SLOTS 0x80U /* Enrollment flag above the slot count. */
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


/* EN: Enroll with nested typed containers. Ownership and cancellation are the
 * same as for styxrpc_named_open_srecord_until; the provider must support this profile.
 * RU: Подключиться с вложенными типизированными контейнерами. Владение и отмена
 * те же, что у styxrpc_named_open_srecord_until. Провайдер должен поддерживать профиль. */
StyxRpcIoOutcome styxrpc_named_open_nested_srecord_until(struct StyxClient *session, const char *path,
    unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);


/* EN: Return one for a schema whose body consists of complete child records.
 * RU: Вернуть единицу для схемы, тело которой состоит из полных дочерних записей. */
int styxrpc_named_srecord_has_children(unsigned long tag);


/* EN: Convert a counted legacy Vector or Structure frame to/from a nested S-record.
 * Return one and transfer a malloc-owned buffer to output and its size to used.
 * On failure, preserve both outputs. The borrowed input must stay stable until return.
 * RU: Преобразовать кадр Vector или Structure во вложенную S-запись и обратно.
 * При успехе вернуть единицу, буфер для free и его длину. При ошибке выходы прежние.
 * Заимствованный вход должен оставаться неизменным до возврата. */
int styxrpc_named_srecord_pack_container(const void *input, size_t size, unsigned char **output, size_t *used);
int styxrpc_named_srecord_unpack_container(const void *input, size_t size, unsigned char **output, size_t *used);


/* EN: Check one whole named S-record and schema-declared sequences within its
 * transport limits. View borrows frame. Unknown nonzero tags are opaque.
 * RU: Проверить целую запись и объявленные схемой последовательности с учётом
 * лимитов канала. View заимствует frame. Неизвестные ненулевые теги непрозрачны. */
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view);


/* EN: Parse a record on an admitted profile. Without containers, their tag
 * IDs remain opaque as in the original unified profile.
 * RU: Проверить запись в согласованном профиле. Без containers их теги
 * остаются непрозрачными как в исходном едином профиле. */
int styxrpc_named_srecord_read_profile(const void *frame, size_t size, int containers, FVM_SUnified *view);


/* EN: Resolve a built-in named channel schema. A NULL result denotes an unknown tag.
 * RU: Получить имя встроенной схемы канала. NULL означает неизвестный тег. */
const char *styxrpc_named_srecord_name(unsigned long tag);

#ifdef __cplusplus
}
#endif
#endif

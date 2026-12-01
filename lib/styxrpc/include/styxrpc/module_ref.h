/* Copyright (c) 2026 bhgv
 * EN: A named-channel reference to an exact published scalar module variable.
 * RU: Ссылка именованного канала на точную опубликованную скалярную переменную.
 */
#ifndef STYXRPC_MODULE_REF_H
#define STYXRPC_MODULE_REF_H
#include "styxrpc/vfs.h"
#include "styxrpc/live_variable.h"
#include "styxrpc/vfs_client.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_MODULE_REF_SCOPE_SIZE 16U /* Nonce for one paired connection. */
#define STYXRPC_MODULE_REF_HEADER 28U /* Magic, version, flags, Qid and scope. */
#define STYXRPC_MODULE_REF_WIRE_MAX (STYXRPC_MODULE_REF_HEADER + STYXRPC_VFS_PATH_MAX) /* Maximum payload bytes. */
#define STYXRPC_MODULE_REF_FORWARD 0U /* Publication on the forward player's ordinary export. */
#define STYXRPC_MODULE_REF_REVERSE 1U /* Publication on the reverse player's ordinary export. */

#define STYXRPC_MODULE_REF_INT 0U /* The original signed Int32BE format. */
#define STYXRPC_MODULE_REF_BIG 1U /* Signed Int64BE. */
#define STYXRPC_MODULE_REF_STRING 2U /* Named Text or Null tag with counted UTF-8. */
#define STYXRPC_MODULE_REF_BIG_SIZE 8U /* Width of one signed Int64 value. */
#define STYXRPC_MODULE_REF_STRING_HEADER 3U /* Name tag and UInt16BE byte count. */
#define STYXRPC_MODULE_REF_STRING_SIZE (STYXRPC_MODULE_REF_STRING_HEADER + STYX_LIVE_STRING_LIMIT) /* Read capacity. */

struct StyxRpcModuleSlot; /* Owner of the current publication. */

typedef struct StyxRpcModuleRef
{
    uint64_t node; /* Qid.path of the opened export, including publication generation. */
    unsigned owner; /* Which peer issued the original ordinary VFS identity. */
    int writable; /* The original opening allows replacement when one. */
    char path[STYXRPC_VFS_PATH_MAX + 1U]; /* Canonical mounted/<image>/.var/<export> spelling. */
    unsigned kind; /* STYXRPC_MODULE_REF_INT, BIG or STRING. */
} StyxRpcModuleRef;


/* EN: Accept only the canonical hosted variable path spelling.
 * RU: Принять только канонический путь опубликованной переменной. */
int styxrpc_module_ref_path(const char *path);


/* EN: Return the published extent and read capacity for kind, or zero for an unknown kind.
 * RU: Вернуть размер публикации и буфера чтения для kind либо ноль для неизвестного вида. */
size_t styxrpc_module_ref_value_size(unsigned kind);


/* EN: Accept only a complete byte encoding of the selected kind.
 * RU: Принимать только полную байтовую запись выбранного вида. */
int styxrpc_module_ref_value_valid(unsigned kind, const void *bytes, size_t size);


/* EN: Read a whole valid value on the exact file, with optional cancellation.
 * Output capacity must fit the whole value. A string may use its actual encoded size.
 * Publish bytes and used only on success.
 * RU: Прочитать целое допустимое значение из точного файла с возможной отменой.
 * Буфер вмещает значение целиком. Для строки можно передать фактический размер кодировки.
 * Выдать bytes и used только при успехе. */
StyxRpcIoOutcome styxrpc_module_ref_read_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    void *bytes, size_t capacity, size_t *used, StyxRpcVfsStop stop, void *state);


/* EN: Write one checked encoding without retrying a lost acknowledgement.
 * RU: Записать одну проверенную запись без повтора после потери подтверждения. */
StyxRpcIoOutcome styxrpc_module_ref_write_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    const void *bytes, size_t size, StyxRpcVfsStop stop, void *state);


/* EN: Encode the descriptor with scope into capacity bytes. Zero rejects it.
 * RU: Закодировать дескриптор со scope в capacity байтах. Ноль означает отказ. */
size_t styxrpc_module_ref_encode(const StyxRpcModuleRef *ref, const void *scope, void *bytes, size_t capacity);


/* EN: Require the expected scope and exact record, leaving out untouched on error.
 * RU: Проверить ожидаемый scope и точную запись, сохранив out при ошибке. */
int styxrpc_module_ref_decode(const void *bytes, size_t size, const void *scope, StyxRpcModuleRef *out);


/* EN: Open ref on its ordinary issuer mount. Require the held file Qid to match.
 * RU: Открыть ref в обычной сессии владельца и сверить Qid открытого файла. */
StyxRpcIoOutcome styxrpc_module_ref_open_remote(struct StyxClient *issuer,
    const StyxRpcModuleRef *ref, StyxRpcVfsFile **out);

/* EN: Open a borrowed descriptor on issuer while polling stop(state).
 * Require the full Qid.path of the issuing publication. On success out owns the fid.
 * RU: Открыть заимствованный дескриптор в issuer с проверкой stop(state).
 * Проверить полный Qid.path выдавшей публикации. При успехе out владеет fid. */
StyxRpcIoOutcome styxrpc_module_ref_open_remote_until(struct StyxClient *issuer,
    const StyxRpcModuleRef *ref, StyxRpcVfsFile **out, StyxRpcVfsStop stop, void *state);


/* EN: Open the exact live slot export on its owner. out must be zeroed.
 * RU: Открыть точный живой экспорт слота у владельца. out изначально обнулён. */
StyxRpcStatus styxrpc_module_ref_open_local(struct StyxRpcModuleSlot *slot,
    const StyxRpcModuleRef *ref, StyxRpcFile *out);


/* EN: Read or replace one signed value using a held local export file.
 * RU: Прочитать либо записать целое знаковое значение открытого локального экспорта. */
StyxRpcStatus styxrpc_module_ref_read_local(StyxRpcFile *file, int32_t *value);
StyxRpcStatus styxrpc_module_ref_write_local(StyxRpcFile *file, int32_t value);

#ifdef __cplusplus
}
#endif
#endif

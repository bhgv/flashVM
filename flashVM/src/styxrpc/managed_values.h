/* Copyright (c) 2026 bhgv
 * EN: Private conversion of value-only managed RPC argument/result lists.
 * RU: Внутреннее преобразование списков управляемого RPC по значению.
 */
#ifndef FVM_STYXRPC_MANAGED_VALUES_H
#define FVM_STYXRPC_MANAGED_VALUES_H
#include "managed_refs.h"

#define FVM_STYXRPC_LIST_ITEMS 48U /* Max top-level values in a 48-byte shape. */
#define FVM_STYXRPC_ARRAY_ITEMS 2048U /* Local per-array conversion limit. */


/* EN: Parse an exact Number or counted signed decimal string as a Limbo big.
 * Preserve out on refusal. Both pointers are borrowed through return.
 * RU: Прочитать точный Number или десятичную строку с длиной как Limbo big.
 * При отказе сохранить out. Оба указателя заимствуются до возврата. */
int fvm_styxrpc_read_big(const FVM_Value *value, int64_t *out);


/* [GC:] EN: Set out to an exact Number or a canonical decimal string owned by context.
 * Call on the owner and keep the result rooted if it must survive further allocations.
 * RU: Записать точный Number или каноническую десятичную строку во владении context.
 * Вызывать у владельца. Удерживать результат корнем при дальнейших выделениях. */
FVM_Result fvm_styxrpc_return_big(FVM_Context *context, int64_t number, FVM_Value *out);


/* [GC:] EN: Copy counted UTF-8 bytes into a string owned by the current context.
 * RU: Скопировать UTF-8 с длиной в строку во владении текущего контекста. */
FVM_Result fvm_styxrpc_return_text(FVM_Context *context, const char *bytes, size_t size, FVM_Value *value);


/* EN: Raise a diagnostic, retaining any prior exception from the runtime.
 * RU: Выдать диагностику с сохранением существующего исключения среды. */
FVM_Result fvm_styxrpc_managed_fail(FVM_Context *context, const char *message);


/* EN: Find the end of a verified type token including its compound fields.
 * RU: Найти конец проверенного токена вместе с составными полями. */
const char *fvm_styxrpc_type_end(const char *type);


/* EN: Verify supported bounded lists and a void or single by-value result.
 * RU: Проверить ограниченные схемы значений и пустой либо одиночный результат. */
int fvm_styxrpc_values_supported(const StyxRpcSchema *schema);


/* EN: Check the bounded AS value grammar for positional graph calls.
 * RU: Проверить ограниченную грамматику значений AS для позиционного графа. */
int fvm_styxrpc_graph_supported(const StyxRpcSchema *schema);


/* EN: Check value input and channel-bearing output, with by-value channel elements.
 * RU: Проверить вход по значению и результат с каналами, чьи элементы идут по значению. */
int fvm_styxrpc_channel_supported(const StyxRpcSchema *schema);


/* EN: Check a scoped profile with channels in value arguments or result.
 * RU: Проверить контекстный профиль с каналами в аргументах или результате. */
int fvm_styxrpc_channel_signature(const StyxRpcSchema *schema);


/* [GC:] EN: Read owned AS values and root them through the caller's scope.
 * RU: Читать собственные значения AS и удерживать их в области корней вызывающего. */
int fvm_styxrpc_values_decode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *shape,
    const FVM_SRecord *record, FVM_Value *values, unsigned capacity, unsigned *count);


/* [GC:] EN: Convert borrowed AS values to bounded wire children; root getter results.
 * RU: Кодировать заимствованные значения с удержанием результатов геттеров. */
int fvm_styxrpc_values_encode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *shape,
    const FVM_Value *values, unsigned count, unsigned char *bytes, size_t capacity, size_t *used);



/* [GC:] EN: Encode a list located at the given method shape offset.
 * RU: Кодировать список со смещением в схеме метода. */
int fvm_styxrpc_values_encode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, unsigned position, const FVM_Value *values, unsigned count,
    unsigned char *bytes, size_t capacity, size_t *used);


/* [GC:] EN: Decode the list at position under the caller's root scope.
 * RU: Декодировать список в позиции position под корнями вызывающего. */
int fvm_styxrpc_values_decode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, unsigned position, const FVM_SRecord *record, FVM_Value *values,
    unsigned capacity, unsigned *count);


/* [GC:] EN: Decode one typed child at position and advance its wire cursor.
 * RU: Декодировать дочернее значение по позиции и сдвинуть курсор протокола. */
int fvm_styxrpc_value_decode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *type, unsigned position, FVM_SRecord *cursor, FVM_Value *value);
#endif

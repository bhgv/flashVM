/* Copyright (c) 2026 bhgv
 * EN: Bridge portable scalar frames and FlashVM value snapshots.
 * RU: Связать переносимые скалярные кадры и снимки значений FlashVM.
 */
#ifndef FVM_STYXRPC_NAMED_VALUES_HPP
#define FVM_STYXRPC_NAMED_VALUES_HPP
#include "flashvm/styxrpc_session.h"
#include "peer_refs.h"

struct FVM_NamedRoute
{
    FVM_StyxRpcSession *vfs; /* Borrowed ordinary session for paths and module references. */
    StyxClient *client;     /* Borrowed issuer used for the named channels and cells. */
    const FVM_PeerRefs *refs; /* Optional module-ref routes and connection scope. */
};

/* EN: Resolve the context's private channel issuer, starting the local service
 * if necessary. Only publish route on success.
 * RU: Найти службу частных каналов контекста и запустить её при необходимости.
 * Выдавать route только при успехе. */
FVM_Result fvm_styxrpc_private_route(FVM_Context *context, FVM_NamedRoute &route);


/* [GC:] EN: Encode value into an owned frame. Release bytes via free.
 * RU: Закодировать value в собственный кадр. Освободить bytes через free. */
FVM_Result fvm_named_encode(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, unsigned char **bytes, size_t *size);


/* [GC:] EN: Pack a named channel message, preserving direct Array reference slots.
 * Return owned bytes for free. Cell value encoding uses fvm_named_encode.
 * RU: Собрать сообщение канала, сохранив прямые ссылочные слоты Array.
 * Вернуть собственный кадр для free. Значения ячеек кодирует fvm_named_encode. */
FVM_Result fvm_named_encode_message(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, unsigned char **bytes, size_t *size);


/* [GC:] EN: Validate the borrowed vector before decoding and attaching its fields.
 * RU: Проверить заимствованный вектор до декодирования и подключения полей. */
FVM_Result fvm_named_decode_vector(FVM_Context *context, const FVM_NamedRoute &route,
    const unsigned char *frame, size_t size, FVM_Value *out);

/* [GC:] EN: Decode a borrowed frame into a by-value snapshot or an issuer-backed alias.
 * RU: Декодировать кадр в снимок либо ссылку с доступом к владельцу. */
FVM_Result fvm_named_decode(FVM_Context *context, const FVM_NamedRoute &route,
    const unsigned char *bytes, size_t size, FVM_Value *out);
/* [GC:] EN: Try a structured frame. NOT_FOUND leaves ordinary/legacy vector encoding to caller.
 * RU: Попробовать структурированный кадр. При NOT_FOUND вызывающий применяет прежний формат. */
FVM_Result fvm_named_encode_structured(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, bool allow_vector, unsigned char **out, size_t *size);


/* [GC:] EN: Decode one snapshot and install typed attachment paths before publishing out.
 * RU: Декодировать снимок и установить ссылки по типизированным путям до выдачи out. */
FVM_Result fvm_named_decode_structured(FVM_Context *context, const FVM_NamedRoute &route,
    const unsigned char *bytes, size_t size, FVM_Value *out);
#endif

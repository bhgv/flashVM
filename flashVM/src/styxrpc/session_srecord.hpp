/* Copyright (c) 2026 bhgv
 * EN: Named-channel dispatch for complete S-records, byte bodies and normal values.
 * RU: Выбор передачи полной S-записи, тела или обычного значения.
 */
#ifndef FVM_SESSION_SRECORD_HPP
#define FVM_SESSION_SRECORD_HPP
#include "session_named_values.hpp"
#include "styxrpc/named_srecord.h"


/* EN: Local receive projection for a port. Only Legacy changes wire admission.
 * RU: Локальное представление приёма. Legacy также выбирает прежнее обрамление. */
enum FVM_RecordMode
{
    FVM_RECORD_LEGACY, /* Existing Styxnamed framing. */
    FVM_RECORD_MIXED,  /* Decode known values; preserve unbound/sequence records. */
    FVM_RECORD_BYTES,  /* Admit only opaque byte bodies on receive. */
    FVM_RECORD_BODY,   /* Return the body of any verified record. */
    FVM_RECORD_WIRE    /* Return the complete S-record for inspection. */
};


/* EN: Select a receive projection from the third channel argument.
 * RU: Выбрать режим приёма по третьему аргументу канала. */
bool fvm_record_mode(const FVM_Value *value, FVM_RecordMode *out);


/* EN: Apply a checked view flag to the caller's default receive projection.
 * RU: Применить проверенный флаг представления к обычному режиму приёма. */
FVM_RecordMode fvm_record_projection(unsigned flags, FVM_RecordMode fallback);


/* [GC:] EN: Encode the supplied argument into an owned frame; caller frees it.
 * RU: Выдать собственный кадр для аргумента; освобождает вызывающий. */
FVM_Result fvm_record_encode(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, bool copy, bool nested, unsigned char **wire, size_t *size);


/* [GC:] EN: Snapshot value under the checked send flags. A view flag also
 * accepts a dense octet Array in the requested representation. Caller frees wire.
 * RU: Снять value с проверенными флагами. Флаг представления также допускает
 * плотный байтовый Array указанного формата. Вызывающий освобождает wire. */
FVM_Result fvm_record_encode_flags(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, unsigned flags, bool nested, unsigned char **wire, size_t *size);


/* [GC:] EN: Project one verified legacy value as a unified frame or body view.
 * RU: Представить проверенное прежнее значение единым кадром или его телом. */
FVM_Result fvm_record_legacy_view(FVM_Context *context, FVM_RecordMode mode,
    const unsigned char *bytes, size_t size, FVM_Value *out);


/* [GC:] EN: Decode exactly one unified frame under mode and the issuer route.
 * RU: Декодировать один единый кадр по mode и маршруту владельца. */
FVM_Result fvm_record_decode(FVM_Context *context, const FVM_NamedRoute &route, FVM_RecordMode mode, bool nested,
    const unsigned char *wire, size_t size, FVM_Value *out);


/* [GC:] EN: Borrow the wrapper's counted view or return NULL on type mismatch.
 * RU: Заимствовать представление объекта или вернуть NULL при несовпадении типа. */
const FVM_SUnified *fvm_record_view(FVM_Context *context, const FVM_Value *value, bool *body);


/* [GC:] EN: Snapshot a verified record as a script view. If source is a record,
 * the new view shares any carrier lease held by that source.
 * RU: Сделать скриптовое представление проверенной записи. Если source является
 * записью, новое представление разделяет удерживаемую им аренду носителя. */
FVM_Result fvm_record_object(FVM_Context *context, const FVM_SUnified &record, bool body, FVM_Value *out,
    bool containers = true, const FVM_Value *source = NULL);


/* [GC:] EN: If value is a record view, move the claimed file out of lease and
 * defer clunk when the last view dies. Other values or errors leave lease owned by the caller.
 * RU: Если value является представлением записи, передать ему открытый файл из lease
 * и отложить clunk при освобождении последнего представления. Для других значений
 * и при ошибке владельцем lease остаётся вызывающий. */
FVM_Result fvm_record_keep_lease(FVM_Context *context, const FVM_Value *value, StyxRpcVfsFile **lease);

#endif

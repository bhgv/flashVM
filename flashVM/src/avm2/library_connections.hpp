/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 clients and explicit domain permissions for owner-queued LocalConnection.
 * RU: Клиенты AS3 и явные разрешения доменов для очередей LocalConnection.
 */
#ifndef FVM_AVM2_LIBRARY_CONNECTIONS_HPP
#define FVM_AVM2_LIBRARY_CONNECTIONS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Translate an AS3 member name to its native service callback name.
 * RU: Перевести имя члена AS3 в имя обработчика общей службы. */
const char *legacy_service_name(GlobalNative id, const char *name);


/* EN: Admit the FP11.0 dispose trait by context's active calling movie.
 * RU: Допустить трейт dispose FP11.0 по активному вызывающему фильму context. */
bool net_stream_dispose_admitted(FVM_Context *context);

/* [GC:] EN: Borrow the rooted receiver's current callback object, or the receiver by default.
 * RU: Заимствовать текущий объект обработчиков получателя или сам получатель по умолчанию. */
FVM_Object *connection_client(FVM_Object &receiver);


/* [GC:] EN: Invoke a public callback on rooted receiver's client with rooted args.
 * Missing callables are ignored. Run on the owner outside an active AS3 frame.
 * RU: Вызвать публичный обработчик клиента удерживаемого receiver с удерживаемыми args.
 * Пропустить отсутствующий обработчик. Вызывать у владельца вне активного кадра AS3. */
FVM_Result call_connection_client(FVM_Object &receiver, const char *name, size_t length,
                                 size_t count, const FVM_Value *args);


/* [GC:] EN: Store a rooted AS3 callback object. Null is rejected with a typed error.
 * RU: Сохранить удерживаемый объект обработчиков AS3. Null вызывает типизированную ошибку. */
FVM_Result set_connection_client(FVM_Object &receiver, const FVM_Value &value);


/* [GC:] EN: Read a typed field from a rooted connection's native state, or return NOT_FOUND.
 * RU: Прочитать типизированное поле нативного соединения либо вернуть NOT_FOUND. */
FVM_Result read_connection_field(FVM_Object &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Copy count domains from rooted args into receiver's explicit grant list.
 * insecure grants also admit a non-TLS sender to a TLS receiver.
 * RU: Скопировать count доменов из удерживаемых args в разрешения receiver.
 * insecure допускает также отправителя без TLS к получателю с TLS. */
FVM_Result grant_local_domains(FVM_Object &receiver, bool insecure, size_t count, const FVM_Value *args);


/* EN: Match an explicit AS3 grant, in addition to the queue's default same-origin rule.
 * RU: Проверить явное разрешение AS3 дополнительно к штатному правилу общего домена. */
bool local_domain_granted(const FVM_Object &receiver, bool insecure, const char *domain);
}
#endif

/* Copyright (c) 2026 bhgv
 * EN: Inspect the owner-side pending byte count of a native AS3 Socket.
 * RU: Получить число ожидающих отправки байтов нативного AS3 Socket во владельце.
 */
#ifndef FVM_AVM2_SOCKET_H
#define FVM_AVM2_SOCKET_H /* Public C89 socket adapter contract. */
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif


/* EN: Read socket's staged bytes plus bytes not yet accepted by TCP.
 * context is the owner, socket is an initialized, rooted Socket of that
 * context, out receives bytes on success (zero when disconnected).
 * No socket I/O, allocation, guest call or wait for remote acknowledgement;
 * takes the short native queue mutex. Only call on the owner's thread, not
 * during collection or teardown. On invalid handles or overflow out is unchanged.
 * The C ABI is independent of historical guest API profiles.
 * RU: Прочитать байты буфера socket и ещё не переданные TCP байты очереди.
 * context — владелец, socket — инициализированный удерживаемый Socket
 * этого контекста, out получает байты при успехе (ноль без соединения).
 * Без сетевого ввода-вывода, выделений, вызовов AS и ожидания подтверждения;
 * захватывает короткий мьютекс очереди. Только в потоке владельца, вне сборки
 * мусора и разрушения. При неверных аргументах или переполнении out сохранён.
 * C ABI не зависит от исторического профиля API гостя. */
FVM_API FVM_Result fvm_avm2_socket_pending(FVM_Context *context, FVM_Object *socket, size_t *out);

#ifdef __cplusplus
}
#endif
#endif

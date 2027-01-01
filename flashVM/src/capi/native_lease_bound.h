/* Copyright (c) 2026 bhgv
 * [GC:] EN: Internal adapter cleanup for unnamed functions retaining a proxy.
 * RU: Внутренняя очистка безымянных функций, удерживающих прокси адаптера.
 */
#ifndef FLASHVM_NATIVE_LEASE_BOUND_H
#define FLASHVM_NATIVE_LEASE_BOUND_H
#include "flashvm/native_lease.h"

#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: Revoke unnamed leases with this exact callback and owner-local
 * capture. Active matches reject the whole operation. No allocation or reentry.
 * RU: Отозвать безымянные регистрации с указанными callback и локальным
 * capture. Активный вызов отменяет всю операцию. Без выделений и повторного входа. */
FVM_Result fvm_native_lease_revoke_bound(FVM_Context *context,
    FVM_NativeFunction callback, FVM_Object *capture);

#ifdef __cplusplus
}


/* [GC:] EN: Borrow the data of a live rooted lease with this exact callback.
 * Only the owner may use the result, before the next possible revocation.
 * RU: Получить данные живой закреплённой регистрации с точным callback.
 * Результат доступен владельцу до следующей возможности отзыва. */
void *fvm_native_lease_data(const FVM_Object *function, FVM_NativeFunction callback);
#endif
#endif

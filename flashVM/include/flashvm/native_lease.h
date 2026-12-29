/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local revocable extension callbacks, without changing the v1 table.
 * RU: Отзываемые локальные вызовы расширений без изменения таблицы v1.
 */
#ifndef FLASHVM_NATIVE_LEASE_H
#define FLASHVM_NATIVE_LEASE_H /* C89 guard / Защита интерфейса C89. */
#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_NATIVE_API_VERSION_2 2UL /* Local lease API / Локальный API отзыва. */

typedef unsigned long FVM_NativeLease; /* Opaque local identity, zero invalid / Локальный номер, ноль недопустим. */


/* [GC:] EN: Register a counted global callback on the owner thread. Preserve
 * out and any previous registration on failure. Keep callback and userdata valid
 * until successful revocation or context destruction. The optional capture must
 * belong to this context. Replacing the name does not revoke a saved Function.
 * RU: Зарегистрировать глобальный вызов по имени явной длины в потоке владельца.
 * При отказе сохранить out и прежнюю регистрацию. Хранить callback и userdata
 * до успешного отзыва или уничтожения контекста. Необязательный capture принадлежит
 * контексту. Замена имени не отзывает сохранённый Function. */
FVM_API FVM_Result fvm_native_lease_register(FVM_Context *context, const char *name, size_t length,
    FVM_NativeFunction callback, void *userdata, FVM_Object *capture, FVM_NativeLease *out);


/* [GC:] EN: Create an unnamed Function and an independent revocation token.
 * The owner must root the returned function before any collection. The lease
 * retains capture, not the Function. Callback and userdata follow register.
 * Neither output changes on failure. Host entry point outside the ABI tables.
 * RU: Создать безымянную функцию и независимый номер для отзыва. Владелец
 * должен закрепить функцию до сборки мусора. Регистрация хранит capture,
 * но не Function. Время жизни callback и userdata как у register. При ошибке
 * оба выхода неизменны. Вход для хоста вне таблиц ABI. */
FVM_API FVM_Result fvm_native_lease_create(FVM_Context *context, FVM_NativeFunction callback,
    void *userdata, FVM_Object *capture, FVM_Object **function, FVM_NativeLease *out);


/* [GC:] EN: Revoke only this generation. Saved Functions stop entering the host
 * and return FVM_NOT_FOUND. Stale or foreign identities return FVM_NOT_FOUND.
 * Zero, invalid owner state or active callback return FVM_INVALID_ARGUMENT.
 * RU: Отозвать только эту регистрацию. Сохранённые функции возвращают FVM_NOT_FOUND
 * без входа в хост. Чужой или устаревший номер даёт FVM_NOT_FOUND. Ноль, неверное
 * состояние владельца или выполняющийся обработчик дают FVM_INVALID_ARGUMENT. */
FVM_API FVM_Result fvm_native_lease_revoke(FVM_Context *context, FVM_NativeLease lease);


/* [GC:] EN: Host-only, owner-thread batch revocation. Borrow count distinct tokens
 * from this context for the duration of the call. A null array is valid only for
 * zero count. No allocation, no host callbacks. An invalid, duplicate, busy,
 * stale or foreign token leaves every registration unchanged. Status codes
 * follow fvm_native_lease_revoke. A successful empty batch is a no-op.
 * RU: Групповой отзыв хостом в потоке владельца. Заимствует count разных номеров
 * этого контекста на время вызова. Нулевой указатель допустим при нулевом размере.
 * Без выделений и вызовов хоста. При ошибке, повторе, активном вызове, устаревшем
 * или чужом номере все регистрации остаются прежними. Коды как при одиночном
 * отзыве. Пустая группа ничего не меняет. */
FVM_API FVM_Result fvm_native_lease_revoke_many(FVM_Context *context, const FVM_NativeLease *leases, size_t count);


/* EN: Separate negotiated layout. The nested v1 remains byte-for-byte compatible.
 * RU: Отдельная согласуемая структура. Вложенная v1 сохраняет прежнюю разметку. */
typedef struct FVM_NativeApiV2
{
    size_t struct_size;       /* Set to sizeof(FVM_NativeApiV2) / Задать размер v2. */
    unsigned long version;   /* FVM_NATIVE_API_VERSION_2. */
    FVM_NativeApiV1 v1;       /* Existing operations and ABI / Прежние операции и ABI. */
    FVM_Result (*lease_register)(FVM_Context *, const char *, size_t, FVM_NativeFunction,
        void *, FVM_Object *, FVM_NativeLease *); /* Install / Установить. */
    FVM_Result (*lease_revoke)(FVM_Context *, FVM_NativeLease); /* Revoke / Отозвать. */
} FVM_NativeApiV2;


/* EN: Query v2 using the exact size, table version and host ABI. Leave out
 * unchanged on any mismatch. The addresses are process-local.
 * RU: Запросить v2 по точному размеру, версии таблицы и ABI хоста. При ошибке
 * out остаётся прежним. Адреса действуют только в данном процессе. */
FVM_API FVM_Result fvm_native_api_query_v2(unsigned long version, unsigned long required_core_abi,
    FVM_NativeApiV2 *out);

#define FVM_NATIVE_API_VERSION_3 3UL /* Group revocation / Групповой отзыв. */


/* EN: Add the existing owner-local group operation without changing v1 or v2.
 * RU: Добавить имеющийся локальный групповой отзыв без изменения v1 или v2. */
typedef struct FVM_NativeApiV3
{
    size_t struct_size;       /* Set to sizeof(FVM_NativeApiV3) / Задать размер v3. */
    unsigned long version;   /* FVM_NATIVE_API_VERSION_3. */
    FVM_NativeApiV2 v2;       /* Complete previous table / Полная прежняя таблица. */
    FVM_Result (*lease_revoke_many)(FVM_Context *, const FVM_NativeLease *, size_t); /* Atomic / Атомарно. */
} FVM_NativeApiV3;


/* EN: Query the exact v3 size, version and host ABI; leave out unchanged on
 * failure. All v2 operations retain their contracts. Batch revocation remains
 * owner-thread-only and does not unload modules; the caller must quiesce all
 * other entry points before unloading. Addresses are process-local.
 * RU: Запросить точные размер, версию v3 и ABI хоста. При отказе сохранить out.
 * Все правила v2 остаются прежними. Групповой отзыв допустим только в потоке
 * владельца и сам не выгружает модуль; перед выгрузкой нужно остановить остальные
 * точки входа. Адреса действуют только в данном процессе. */
FVM_API FVM_Result fvm_native_api_query_v3(unsigned long version, unsigned long required_core_abi,
    FVM_NativeApiV3 *out);

#ifdef __cplusplus
}
#endif
#endif

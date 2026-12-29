/* Copyright (c) 2026 bhgv
 * EN: Trusted host-only local module loading with negotiated C ABI and leases.
 * RU: Локальная загрузка доверенных модулей хостом с согласованным C ABI и отзывом.
 */
#ifndef FLASHVM_NATIVE_MODULE_H
#define FLASHVM_NATIVE_MODULE_H
#include "native_lease.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_NATIVE_MODULE_VERSION_1 1UL /* Fixed descriptor / Фиксированный дескриптор. */
#define FVM_NATIVE_MODULE_SYMBOL_V1 "flashvm_native_module_v1" /* Data export / Экспорт данных. */

#if defined(_WIN32)
#define FVM_NATIVE_MODULE_PUBLIC __declspec(dllexport)
#elif defined(__GNUC__)
#define FVM_NATIVE_MODULE_PUBLIC __attribute__((visibility("default")))
#else
#define FVM_NATIVE_MODULE_PUBLIC
#endif

typedef struct FVM_NativeModule FVM_NativeModule; /* Host-owned opaque handle / Непрозрачный handle хоста. */


/* EN: Static module export, with counted global name and ordinary callback.
 * RU: Статический экспорт модуля: имя глобальной функции с длиной и обычный callback. */
typedef struct FVM_NativeModuleExportV1
{
    const char *name;          /* Immutable module-owned bytes / Неизменные байты модуля. */
    size_t name_length;        /* Count without terminator / Длина без терминатора. */
    FVM_NativeFunction call;   /* Module entry point / Точка входа модуля. */
} FVM_NativeModuleExportV1;


/* EN: Export one constant data symbol named FVM_NATIVE_MODULE_SYMBOL_V1,
 * with C linkage. All fields and exports stay immutable until unloading.
 * No generated AS stubs or direct links to FlashVM are necessary.
 * RU: Экспортировать одну константу с именем FVM_NATIVE_MODULE_SYMBOL_V1
 * и связностью C. Поля и exports неизменны до выгрузки.
 * Генерация AS-заглушек и линковка с FlashVM не нужны. */
typedef struct FVM_NativeModuleDescriptorV1
{
    size_t struct_size;       /* Set to exact sizeof / Задать точный sizeof. */
    unsigned long version;   /* FVM_NATIVE_MODULE_VERSION_1. */
    unsigned long core_abi;  /* FVM_ABI_VERSION. */
    unsigned long api_version; /* FVM_NATIVE_API_VERSION_3. */
    size_t export_count;      /* Number of static descriptors / Число дескрипторов. */
    const FVM_NativeModuleExportV1 *exports; /* Borrowed array / Заимствованный массив. */
} FVM_NativeModuleDescriptorV1;


/* EN: Each module callback receives a pointer to this record as userdata.
 * The record and addresses are borrowed until successful close; the supplied
 * application userdata is never freed by the loader. Caller context is still
 * the ordinary first argument to FVM_NativeFunction.
 * RU: Каждый callback модуля получает указатель на эту запись как userdata.
 * Запись и адреса заимствованы до успешного закрытия; userdata приложения
 * загрузчик не освобождает. Контекст вызывающего — первый аргумент FVM_NativeFunction. */
typedef struct FVM_NativeModuleCallV1
{
    const FVM_NativeApiV3 *api; /* Copied host table / Копия таблицы хоста. */
    void *userdata;            /* Application state / Состояние приложения. */
} FVM_NativeModuleCallV1;


/* EN: Load an explicitly authorized absolute UTF-8 filesystem path on the
 * context's owner thread; OS loader handles architecture and dependencies.
 * Only trusted native code: library initialization can run before validation.
 * No guest file access or DisVM VFS policy. No registration during open.
 * Invalid arguments: INVALID_ARGUMENT; OS open failure: NOT_FOUND; missing
 * descriptor or unsupported version/ABI/backend: UNSUPPORTED. Preserve out
 * on failure. The context and application userdata must outlive the handle.
 * RU: Загрузить явно разрешённый абсолютный путь UTF-8 в потоке владельца.
 * Архитектуру и зависимости проверяет ОС. Только доверенный нативный код:
 * инициализация библиотеки может выполниться до проверки дескриптора.
 * Нет гостевого доступа к файлам или политики DisVM VFS. Без регистрации
 * при open. Неверные аргументы: INVALID_ARGUMENT; отказ ОС: NOT_FOUND;
 * нет дескриптора, неподдерживаемая версия/ABI/backend: UNSUPPORTED.
 * При ошибке out неизменен. Контекст и userdata должны пережить handle. */
FVM_API FVM_Result fvm_native_module_open(FVM_Context *context, const char *absolute_path,
    void *userdata, FVM_NativeModule **out);


/* EN: Inspect immutable export metadata on the owner thread. Outputs are
 * unchanged on error. Names are borrowed, not necessarily zero-terminated,
 * and only valid until close. Malformed exports fail at access/registration.
 * RU: Прочитать неизменяемые метаданные экспорта в потоке владельца.
 * При ошибке выходы неизменны. Имена заимствованы, могут не иметь нуля,
 * действуют до close. Неверные записи отклоняются при чтении/регистрации. */
FVM_API FVM_Result fvm_native_module_export_count(const FVM_NativeModule *module, size_t *out);
FVM_API FVM_Result fvm_native_module_export_name(const FVM_NativeModule *module, size_t export_index,
    const char **name, size_t *length);


/* [GC:] EN: Register one export by index in the owning context with the
 * existing rooted lease API. Repeated/replacement registrations are tracked
 * independently; no new entry remains on failure. Caller retains normal
 * capture ownership and thread rules. No other module callback registration
 * is tracked; extensions must not leave independent callbacks or threads.
 * RU: Зарегистрировать экспорт по индексу в контексте владельца через
 * существующий API отзыва с корнями GC. Повторы и замены отслеживаются
 * отдельно; при отказе новая запись не остаётся. Прежние правила capture и
 * потока. Другие регистрации загрузчик не отслеживает; модуль не должен
 * оставлять независимые callbacks или потоки. */
FVM_API FVM_Result fvm_native_module_register(FVM_NativeModule *module, size_t export_index,
    FVM_Object *capture);


/* [GC:] EN: Close before destroying the owning context, after the host has
 * quiesced all external entry points. Atomically revoke every tracked lease,
 * then unload. Busy/reentrant callbacks or invalid leases prevent unloading;
 * retry on the owner thread. Failure preserves the handle; after an OS close
 * failure the leases remain revoked and only another close is permitted.
 * Success consumes the handle. Saved Functions no longer enter module code.
 * RU: Закрыть до уничтожения контекста после остановки внешних точек входа.
 * Атомарно отозвать все учтённые регистрации, затем выгрузить. Активный/
 * повторный callback или неверная регистрация блокируют выгрузку; повторить
 * в потоке владельца. При отказе handle сохраняется; после ошибки выгрузки
 * регистрации отозваны и допустим только повтор close. Успех поглощает
 * handle. Сохранённые функции больше не входят в код модуля. */
FVM_API FVM_Result fvm_native_module_close(FVM_NativeModule *module);

#ifdef __cplusplus
}
#endif
#endif

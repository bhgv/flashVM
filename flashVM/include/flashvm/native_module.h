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


#define FVM_NATIVE_MODULE_VERSION_2 2UL /* Stack exports / Экспорты стека. */
#define FVM_NATIVE_MODULE_SYMBOL_V2 "flashvm_native_module_v2" /* Data export / Экспорт данных. */


/* [GC:] EN: Stable per-open state and the existing process-local C table.
 * Context belongs to the stack's owner. Only host userdata is borrowed.
 * RU: Состояние одного открытия и прежняя локальная таблица C.
 * Контекст принадлежит владельцу стека. Userdata хоста заимствовано. */
typedef struct FVM_NativeModuleCallV2
{
    const FVM_NativeApiV3 *api; /* Copied host table / Копия таблицы хоста. */
    void *userdata;            /* Host data / Данные хоста. */
    void *state;               /* Module-owned state / Состояние модуля. */
} FVM_NativeModuleCallV2;


/* [GC:] EN: Arguments at 1..n on a rooted owner-local stack. Return 0 or 1
 * result (top), or a negative FVM_Result. No longjmp or cross-ABI exceptions.
 * RU: Аргументы 1..n на удерживаемом локальном стеке. Вернуть 0 или 1
 * результат (верх стека) либо отрицательный FVM_Result. Без longjmp и исключений. */
typedef int (*FVM_NativeModuleStackCall)(FVM_Context *, FVM_Stack *, const FVM_NativeModuleCallV2 *);


/* EN: One immutable stack export. RU: Неизменяемый экспорт стека. */
typedef struct FVM_NativeModuleExportV2
{
    const char *name;                /* Counted name / Имя с длиной. */
    size_t name_length;              /* Bytes excluding NUL / Байты без нуля. */
    FVM_NativeModuleStackCall call;  /* Stack callback / Callback стека. */
} FVM_NativeModuleExportV2;


/* EN: One optional state constructor paired with a destructor. Called only
 * after descriptor and API negotiation. On failure constructor owns cleanup.
 * Destruction occurs once after revocation or owner detach, before unload;
 * neither hook may call VM APIs or retain handles into the owner.
 * RU: Необязательная парная инициализация/очистка состояния после проверки ABI.
 * При ошибке инициализатор освобождает свои ресурсы. Очистка один раз после
 * отзыва или отсоединения владельца до выгрузки. Хуки не входят в API ВМ. */
typedef struct FVM_NativeModuleDescriptorV2
{
    size_t struct_size;       /* Exact size / Точный размер. */
    unsigned long version;   /* FVM_NATIVE_MODULE_VERSION_2. */
    unsigned long core_abi;  /* FVM_ABI_VERSION. */
    unsigned long api_version; /* FVM_NATIVE_API_VERSION_3. */
    size_t export_count;      /* Count / Число экспортов. */
    const FVM_NativeModuleExportV2 *exports; /* Immutable entries / Записи. */
    FVM_Result (*open_state)(void *userdata, void **state); /* Allocate / Создать. */
    void (*close_state)(void *state); /* Release once / Освободить один раз. */
} FVM_NativeModuleDescriptorV2;


/* EN: Load an explicitly authorized absolute UTF-8 filesystem path on the
 * context's owner thread; OS loader handles architecture and dependencies.
 * Only trusted native code: library initialization can run before validation.
 * No guest file access or DisVM VFS policy. No registration during open.
 * Invalid arguments: INVALID_ARGUMENT; OS open failure: NOT_FOUND; missing
 * descriptor or unsupported version/ABI/backend: UNSUPPORTED. Preserve out
 * on failure. Application userdata must outlive the handle. The owner may be destroyed
 * first; then the host handle is detached and only close is allowed.
 * RU: Загрузить явно разрешённый абсолютный путь UTF-8 в потоке владельца.
 * Архитектуру и зависимости проверяет ОС. Только доверенный нативный код:
 * инициализация библиотеки может выполниться до проверки дескриптора.
 * Нет гостевого доступа к файлам или политики DisVM VFS. Без регистрации
 * при open. Неверные аргументы: INVALID_ARGUMENT; отказ ОС: NOT_FOUND;
 * нет дескриптора, неподдерживаемая версия/ABI/backend: UNSUPPORTED.
 * При ошибке out неизменен. Userdata должно пережить handle. Владелец
 * может быть уничтожен первым; тогда handle отсоединён и доступен только close. */
FVM_API FVM_Result fvm_native_module_open(FVM_Context *context, const char *absolute_path,
    void *userdata, FVM_NativeModule **out);


/* EN: Inspect immutable export metadata on the owner thread. Outputs are
 * unchanged on error. Names are borrowed, not necessarily zero-terminated,
 * and only valid until owner teardown or close. Detached handles return
 * INVALID_ARGUMENT. Malformed exports fail at access/registration.
 * RU: Прочитать неизменяемые метаданные экспорта в потоке владельца.
 * При ошибке выходы неизменны. Имена заимствованы, могут не иметь нуля,
 * действуют до закрытия владельца или close. Отсоединённый handle возвращает
 * INVALID_ARGUMENT. Неверные записи отклоняются при чтении/регистрации. */
FVM_API FVM_Result fvm_native_module_export_count(const FVM_NativeModule *module, size_t *out);
FVM_API FVM_Result fvm_native_module_export_name(const FVM_NativeModule *module, size_t export_index,
    const char **name, size_t *length);


/* [GC:] EN: Register one export by index in the owning context with the
 * existing rooted lease API. Repeated/replacement registrations are tracked
 * independently; no new entry remains on failure. Caller retains normal
 * capture ownership and thread rules. No other module callback registration
 * is tracked; extensions must not leave independent callbacks or threads.
 * Registration on a detached handle returns INVALID_ARGUMENT.
 * RU: Зарегистрировать экспорт по индексу в контексте владельца через
 * существующий API отзыва с корнями GC. Повторы и замены отслеживаются
 * отдельно; при отказе новая запись не остаётся. Прежние правила capture и
 * потока. Другие регистрации загрузчик не отслеживает; модуль не должен
 * оставлять независимые callbacks или потоки. Регистрация отсоединённого
 * handle возвращает INVALID_ARGUMENT. */
FVM_API FVM_Result fvm_native_module_register(FVM_NativeModule *module, size_t export_index,
    FVM_Object *capture);


/* [GC:] EN: Return one unnamed Function for this export on the owner thread.
 * Root it before GC. The module owns its lease through close. Optional capture
 * belongs to the owner. Failure preserves *function and all globals.
 * RU: Вернуть безымянный Function экспорта в потоке владельца. Закрепить его
 * до GC. Модуль владеет регистрацией до close. Необязательный capture
 * принадлежит владельцу. При ошибке *function и глобальные имена неизменны. */
FVM_API FVM_Result fvm_native_module_function(FVM_NativeModule *module, size_t export_index,
    FVM_Object *capture, FVM_Object **function);


/* [GC:] EN: Close on the owner thread after the host has quiesced all external
 * entry points, either before owner destruction or after completed teardown.
 * Atomically revoke all tracked leases on a live owner, then unload. Owner
 * teardown detaches the handle without unloading; the host must still close
 * it. Busy/reentrant callbacks, teardown or invalid leases prevent unloading.
 * Do not destroy the owner during a module operation: destruction is refused.
 * Failure preserves the handle; after an OS close failure only another close
 * is permitted. Success consumes the handle. Saved Functions no longer call
 * module code.
 * RU: Закрыть в потоке владельца после остановки внешних точек входа до
 * уничтожения владельца или после полностью завершённой очистки. У живого
 * владельца атомарно отозвать регистрации, затем выгрузить. При уничтожении
 * владельца handle отсоединяется без выгрузки; хост обязан выполнить close.
 * Активный/вложенный callback, очистка или ошибочная регистрация блокируют
 * выгрузку. Не уничтожать владельца во время операции модуля: будет отказ.
 * При отказе handle сохраняется; после ошибки ОС допустим только повтор
 * close. Успех поглощает handle. Сохранённые функции больше не входят в модуль. */
FVM_API FVM_Result fvm_native_module_close(FVM_NativeModule *module);

#ifdef __cplusplus
}
#endif
#endif

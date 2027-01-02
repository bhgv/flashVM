/* Copyright (c) 2026 bhgv
 * EN: Trusted, explicitly supplied AIR-style callbacks on FlashVM native leases.
 * RU: Явно переданные доверенные обработчики AIR на отзываемых функциях FlashVM.
 */
#ifndef FLASHVM_FRE_H
#define FLASHVM_FRE_H /* C89 host API / API хоста C89. */
#include "fre_values.h"
#include "ane.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_FRE_FUNCTION_LIMIT 4096U /* Functions per context / Функций на контекст. */
#define FVM_FRE_NAME_LIMIT 1024U     /* Name or type bytes without NUL / Байты имени или типа без нуля. */

typedef struct FVM_FREExtension FVM_FREExtension; /* Host-owned extension / Расширение хоста. */
typedef struct FVM_FREContext FVM_FREContext;     /* Host-owned instance / Экземпляр хоста. */


/* EN: One initializer-provided entry. Names are copied. The host keeps code
 * and functionData valid through the context finalizer.
 * RU: Запись инициализатора. Имя копируется. Хост хранит код и functionData
 * до завершения финализатора контекста. */
typedef struct FRENamedFunction
{
    const uint8_t *name; /* NUL-terminated UTF-8 / UTF-8 с нулём. */
    void *functionData; /* Borrowed by function / Заимствовано обработчиком. */
    FREFunction function; /* Trusted entry / Доверенная функция. */
} FRENamedFunction;


/* EN: Use extensionData and optional type to initialize context. Return a
 * readable table of count entries valid until the host creation call returns.
 * RU: Инициализировать context с extensionData и необязательным type.
 * Вернуть count читаемых записей table до завершения вызова создания. */
typedef void (*FREContextInitializer)(void *extensionData, const uint8_t *type,
    FREContext context, uint32_t *count, const FRENamedFunction **table);


/* EN: Release native state of context. Its native data remains accessible here.
 * RU: Освободить ресурсы context. Его нативные данные ещё доступны здесь. */
typedef void (*FREContextFinalizer)(FREContext context);


/* EN: Set extensionData, required context initializer and optional finalizer.
 * RU: Задать extensionData, обязательный инициализатор и необязательный финализатор. */
typedef void (*FREInitializer)(void **extensionData, FREContextInitializer *init,
    FREContextFinalizer *finish);


/* EN: Release extensionData after every context has closed.
 * RU: Освободить extensionData после всех контекстов. */
typedef void (*FREFinalizer)(void *extensionData);


/* [GC:] EN: Open a trusted extension on the owner thread. Supply initializer and
 * optional finalizer directly. Keep both callable through close. Success writes
 * an owned extension to out. No filesystem, dynamic linking or automatic loading.
 * RU: Открыть доверенное расширение в потоке owner. Передать initializer и
 * необязательный finalizer напрямую, сохранить до закрытия. При успехе out
 * получает расширение хоста. Без файлов, динамической линковки или автозагрузки. */
FVM_API FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out);


/* EN: Host registration for an already linked or independently loaded
 * extension. Each name is a counted string without a trailing NUL.
 * RU: Регистрация уже слинкованного либо отдельно загруженного расширения.
 * Каждое имя передаётся с длиной без завершающего нуля. */
typedef struct FVM_FREBinding
{
    unsigned long struct_size; /* sizeof(FVM_FREBinding). */
    FVM_ANESpan id;            /* Extension ID / Идентификатор расширения. */
    FVM_ANESpan version;       /* Exact versionNumber / Точная версия. */
    FVM_ANESpan platform;      /* Exact target / Точная платформа. */
    FVM_ANESpan library;       /* File name / Имя библиотеки. */
    FVM_ANESpan initializer;   /* Required name / Обязательное имя. */
    FVM_ANESpan finalizer;     /* Empty when absent / Пусто при отсутствии. */
    const void *image;         /* Host reference bytes / Эталонные байты хоста. */
    size_t image_size;         /* Reference length / Длина эталона. */
    FREInitializer open;       /* Trusted entry / Доверенная функция. */
    FREFinalizer close;        /* Optional cleanup / Необязательная очистка. */
} FVM_FREBinding;


/* [GC:] EN: On the owner thread, verify a borrowed archive and binding.
 * Check both libraries and the host's reference bytes before opening.
 * Keep callbacks alive through close. Success writes an owned extension.
 * RU: В потоке owner проверить заимствованные архив и привязку. До открытия
 * проверить обе библиотеки и эталон хоста. Обработчики живут до закрытия.
 * При успехе выдать расширение, которым владеет хост. */
FVM_API FVM_Result fvm_fre_extension_open_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, FVM_FREExtension **out);


/* EN: Create one owned context from extension and nullable terminated UTF-8
 * type on the owner thread. Validate the entire table before publishing out.
 * RU: Создать контекст extension с типом type (UTF-8 с нулём или NULL)
 * в потоке владельца. Проверить всю таблицу до записи в out. */
FVM_API FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out);


/* [GC:] EN: Find a counted UTF-8 name of length bytes on the owner thread.
 * Return a borrowed private Function in out, pinned until context disposal.
 * Pin separately to keep the revoked Function beyond that point.
 * RU: Найти имя UTF-8 длиной length байтов в потоке владельца. В out вернуть
 * заимствованную частную Function, закреплённую до освобождения context.
 * Для хранения после отзыва нужно своё закрепление. */
FVM_API FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out);


/* [GC:] EN: Revoke every issued Function and finalize context on its owner
 * thread, even after VM destruction. Busy rejection preserves the handle.
 * Success consumes context. A throwing finalizer also consumes it (FVM_ERROR).
 * RU: Отозвать все функции и завершить context в потоке владельца, в том числе
 * после уничтожения VM. При занятости handle остаётся. Успех или исключение
 * финализатора (FVM_ERROR) уничтожают handle. */
FVM_API FVM_Result fvm_fre_context_dispose(FVM_FREContext *context);


/* [GC:] EN: Release guest contexts and finalize after all host contexts, on the owner
 * thread. Success or a throwing finalizer (FVM_ERROR) consumes extension.
 * RU: Освободить экземпляры AS3 после закрытия контекстов хоста. Успех
 * или исключение финализатора (FVM_ERROR) уничтожают extension. */
FVM_API FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension);


/* EN: Borrow the native data pointer from the current callback's context.
 * Write out only on success, including NULL if no data was set.
 * RU: Заимствовать нативный указатель context текущего вызова. Записать out
 * только при успехе, включая NULL, если данные не заданы. */
FVM_API FREResult FREGetContextNativeData(FREContext context, void **out);


/* EN: Associate data with the active context. The caller retains ownership.
 * RU: Связать data с активным context. Владение остаётся у вызывающего. */
FVM_API FREResult FRESetContextNativeData(FREContext context, void *data);


/* EN: Read a copied primitive or pinned local object into a fresh handle.
 * Initial null and object slots after owner detach give NULL. Failure preserves out.
 * RU: Прочитать копию примитива или закреплённый локальный объект в новый токен.
 * Начальный null и слот объекта после отсоединения дают NULL. При отказе out неизменен. */
FVM_API FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);


/* EN: Copy a primitive or pin an admitted local object in the active context.
 * NULL clears it; stale tokens or allocation errors preserve the old value.
 * RU: Скопировать примитив или закрепить допущенный объект активного context.
 * NULL очищает слот; старый токен или ошибка памяти сохраняют прежнее значение. */
FVM_API FREResult FRESetContextActionScriptData(FREContext context, FREObject value);


/* EN: Register one owner-local AIR factory under a copied ID. guest_limit
 * bounds simultaneous script instances. No host instance is transferred.
 * RU: Зарегистрировать фабрику AIR владельца под копией имени. guest_limit
 * ограничивает число одновременных экземпляров AS3. Объекты хоста не передаются. */
FVM_API FVM_Result fvm_fre_extension_publish(FVM_FREExtension *extension,
    const char *identity, size_t guest_limit);


#define FVM_FRE_STATUS_LIMIT 64U        /* Pending per context / Событий на контекст. */
#define FVM_FRE_STATUS_TEXT_LIMIT 4096U /* Bytes per field without NUL / Байтов поля без нуля. */


/* EN: One copied status, valid independently of context and producer.
 * RU: Копия события, независимая от контекста и отправителя. */
typedef struct FVM_FREStatus
{
    char code[FVM_FRE_STATUS_TEXT_LIMIT + 1];  /* UTF-8 code / Код UTF-8. */
    char level[FVM_FRE_STATUS_TEXT_LIMIT + 1]; /* UTF-8 level / Уровень UTF-8. */
} FVM_FREStatus;


/* EN: From any thread, enqueue terminated UTF-8 code and level for a live
 * callback token context. Copies both strings. No script runs on this thread.
 * RU: Из любого потока поставить в очередь живого токена context копии code
 * и level в UTF-8 с нулём. Скрипт не вызывается в потоке отправителя. */
FVM_API FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level);


/* EN: Install or clear a host wake for all instances of extension.
 * The callback may run on any posting thread under the status registry
 * lock; it must only signal, not block, enter the VM, or call FRE.
 * A pending queue signals immediately when installing a non-null wake.
 * Replacing or clearing the wake synchronizes with prior invocations.
 * RU: Установить или снять сигнал хоста для всех экземпляров extension.
 * Сигнал возможен из любого потока под мьютексом реестра; только разбудить
 * хост, без ожидания, входа в VM или FRE. При наличии событий новый сигнал
 * вызывается сразу. Замена и снятие синхронизированы с прежними вызовами. */
FVM_API FVM_Result fvm_fre_extension_status_notify(FVM_FREExtension *extension,
    void (*wake)(void *), void *state);


/* EN: Read the total queued status count across extension instances on
 * the idle owner; pending is unchanged on failure.
 * RU: Прочитать общее число ожидающих событий экземпляров extension в
 * свободном потоке владельца; при отказе pending не меняется. */
FVM_API FVM_Result fvm_fre_extension_status_pending(FVM_FREExtension *extension, size_t *pending);


/* EN: On the idle owner thread remove the oldest status from context into
 * out. FVM_NOT_FOUND for an empty queue. Failures leave out unchanged.
 * RU: В свободном потоке владельца извлечь старейшее событие context в out.
 * Пустая очередь даёт FVM_NOT_FOUND. Ошибка сохраняет out. */
FVM_API FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context, FVM_FREStatus *out);


/* [GC:] EN: On the owner thread, consume one queued status from context
 * and dispatch it to the AVM2 EventDispatcher target. A listener failure
 * does not enqueue a duplicate. Invalid targets do not consume the event.
 * RU: В потоке владельца извлечь одно событие context и доставить его
 * диспетчеру AVM2 target. Сбой слушателя не дублирует событие. Ошибочный
 * получатель оставляет событие в очереди. */
FVM_API FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context, FVM_Object *target);


/* [GC:] EN: Borrow one pinned Function that takes a UTF-8 name followed
 * by arguments for any entry in this context. Revoke on context disposal.
 * Owner thread only. Keep out unchanged on failure.
 * RU: Заимствовать закреплённую Function, принимающую имя UTF-8 и аргументы
 * любой записи этого контекста. Отозвать при удалении контекста. Только
 * поток владельца. При отказе сохранить out. */
FVM_API FVM_Result fvm_fre_context_dispatcher(FVM_FREContext *context, FVM_Object **out);


/* [GC:] EN: Borrow a stable AVM2 EventDispatcher with a context-local
 * call(name, ...) method. The context pins this object through disposal.
 * Owner thread only. Return it unchanged on repeated successful requests.
 * RU: Заимствовать постоянный EventDispatcher AVM2 с локальным методом
 * call(name, ...). Контекст удерживает объект до удаления. Только поток
 * владельца. Повторный успешный запрос возвращает тот же объект. */
FVM_API FVM_Result fvm_fre_context_object(FVM_FREContext *context, FVM_Object **out);



/* EN: Reserve a published ID and a positive guest quota on owner. The
 * initializer runs only when AIR 50+ requests this registration. Keep
 * both callbacks live until closing the returned extension.
 * RU: Занять имя и положительный лимит экземпляров у owner. Запускать
 * инициализатор только по запросу AIR 50+. Хранить оба обработчика до
 * закрытия возвращённого расширения. */
FVM_API FVM_Result fvm_fre_extension_defer(FVM_Context *owner, const char *identity,
    size_t guest_limit, FREInitializer initializer, FREFinalizer finalizer, FVM_FREExtension **out);


/* EN: Verify archive and binding now, reserve the exact descriptor ID and
 * defer just the host initializer. Borrow input bytes only during the call.
 * RU: Проверить архив и привязку сразу, занять точный ID дескриптора,
 * отложить только запуск инициализатора хоста. Байты нужны до возврата. */
FVM_API FVM_Result fvm_fre_extension_defer_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, size_t guest_limit, FVM_FREExtension **out);

#ifdef __cplusplus
}
#endif
#endif

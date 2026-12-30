/* Copyright (c) 2026 bhgv
 * EN: Trusted, explicitly supplied AIR-style callbacks on FlashVM native leases.
 * RU: Явно переданные доверенные обработчики AIR на отзываемых функциях FlashVM.
 */
#ifndef FLASHVM_FRE_H
#define FLASHVM_FRE_H /* C89 host API / API хоста C89. */
#include "fre_values.h"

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


/* [GC:] EN: Finalize extension after disposing every context, on the owner
 * thread. Success or a throwing finalizer (FVM_ERROR) consumes extension.
 * RU: Завершить extension после всех контекстов в потоке владельца. Успех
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


/* EN: Copy the active context's primitive to a fresh local out handle.
 * Initial null gives NULL. Failure preserves out.
 * RU: Скопировать примитив активного context в новый локальный токен out.
 * Начальный null даёт NULL. При ошибке out сохраняется. */
FVM_API FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);


/* EN: Save a private copy of value in the active context. NULL clears it.
 * A stale token or allocation error preserves the previous value.
 * RU: Сохранить копию value в активном context. NULL очищает слот.
 * При старом токене или ошибке памяти прежнее значение сохраняется. */
FVM_API FREResult FRESetContextActionScriptData(FREContext context, FREObject value);

#ifdef __cplusplus
}
#endif
#endif

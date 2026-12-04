/* Copyright (c) 2026 bhgv
 * EN: Owner-thread native container bridge for AVM1 ExternalInterface.
 * RU: Интерфейс контейнера ExternalInterface для потока-владельца AVM1.
 */
#ifndef FLASHVM_AVM1_EXTERNAL_H
#define FLASHVM_AVM1_EXTERNAL_H /* C89 native container API. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_EXTERNAL_CALL 0U     /* Call an operation exported by the container. */
#define FVM_AVM1_EXTERNAL_REGISTER 1U /* Ask the container to authorize a callback name. */


/* EN: Authorize a registration or run an exported method. name and source are
 * terminated borrowed strings. The source may be empty when none is known.
 * REGISTER has no arguments and ignores out. CALL supplies borrowed args and
 * accepts a result owned by context. Return FVM_NOT_FOUND or FVM_UNSUPPORTED
 * to deny a name. The owner thread enters this callback synchronously.
 * RU: Разрешить регистрацию или выполнить метод контейнера. name и source
 * заимствуются на время вызова. Если источник неизвестен, source пуст.
 * REGISTER не использует args и out. CALL принимает аргументы и возвращает
 * значение контекста. FVM_NOT_FOUND и FVM_UNSUPPORTED означают отказ.
 * Вызов синхронен и выполняется в потоке-владельце context. */
typedef FVM_Result (*FVM_AVM1ExternalHost)(FVM_Context *context, unsigned int operation,
    const char *source, const char *name, unsigned int argc, const FVM_Value *args, FVM_Value *out, void *userdata);


/* EN: Bind the owner-thread host callback and its borrowed userdata. Binding
 * null disables the interface. Rebinding clears previous script registrations.
 * RU: Назначить обработчик хоста и заимствованные userdata из потока-владельца.
 * Null отключает интерфейс. Замена удаляет прежние регистрации скрипта. */
FVM_API FVM_Result fvm_avm1_set_external_host(FVM_Context *, FVM_AVM1ExternalHost, void *);


/* [GC:] EN: Invoke a registered callback by name with borrowed arguments from
 * the context owner. Return FVM_NOT_FOUND for an unregistered name. The result
 * follows the ordinary fvm_function_invoke ownership rules.
 * RU: Вызвать зарегистрированный обработчик по имени с аргументами потока-
 * владельца. FVM_NOT_FOUND означает неизвестное имя. Правила владения
 * результатом совпадают с fvm_function_invoke. */
FVM_API FVM_Result fvm_avm1_external_invoke(FVM_Context *, const char *, unsigned int,
    const FVM_Value *, FVM_Value *);

#ifdef __cplusplus
}
#endif
#endif

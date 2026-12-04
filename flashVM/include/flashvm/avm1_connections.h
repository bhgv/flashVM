/* Copyright (c) 2026 bhgv
 * EN: Owner-thread event delivery and host authorization for AVM1 connections.
 * RU: Доставка событий AVM1 и разрешение соединений хостом в потоке-владельце.
 */
#ifndef FLASHVM_AVM1_CONNECTIONS_H
#define FLASHVM_AVM1_CONNECTIONS_H /* Public C89 connection interface. */
#include "flashvm.h"
#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Authorize one XMLSocket destination. Source (possibly empty) and normalized host
 * are borrowed NUL-terminated strings. Return nonzero to allow. Called on the VM
 * owner before DNS or TCP, with no network lock held. Do not reenter the context.
 * RU: Разрешить адрес XMLSocket. Source (возможно пустой) и нормализованный host —
 * заимствованные строки с завершающим NUL. Ненулевой результат разрешает адрес.
 * Вызов в потоке VM до DNS и TCP без сетевой блокировки. Не входить повторно в VM. */
typedef int (*FVM_AVM1XMLSocketPolicy)(void *userdata, const char *source, const char *host, unsigned int port);


/* EN: Replace the owner-thread XMLSocket policy for future connects. An installed
 * callback alone decides whether to connect, without querying script-registered policy
 * endpoints. Userdata is borrowed until replacement or destroy. Null restores HTTP(S)
 * same-host access and the registered socket policy path for remote SWF 7–8.
 * Ports below 1024 are rejected before all checks.
 * RU: Заменить политику XMLSocket для будущих соединений у владельца. При установленном
 * обработчике допуск определяет он, без опроса адресов политик из скрипта. Userdata
 * заимствуется до замены или завершения контекста. Null возвращает доступ с HTTP(S)
 * к тому же узлу и через зарегистрированные политики для удалённых SWF 7–8.
 * Порты ниже 1024 отклоняются до проверок. */
FVM_API FVM_Result fvm_avm1_set_xml_socket_policy(FVM_Context *, FVM_AVM1XMLSocketPolicy, void *userdata);


/* EN: Enable same-effective-UID LocalConnection between Linux OS_PORTS
 * processes on the context owner. Call before binding or queuing sends.
 * Repeated enabling is allowed. Other builds return FVM_UNSUPPORTED.
 * RU: Разрешить LocalConnection между процессами одного UID в Linux
 * OS_PORTS. Вызвать у владельца до регистрации или отправки. Повторный
 * вызов допустим. Другие сборки возвращают FVM_UNSUPPORTED. */
FVM_API FVM_Result fvm_avm1_enable_local_connection_ipc(FVM_Context *);


/* [GC:] EN: Deliver queued XMLSocket and LocalConnection events on the context owner.
 * No DNS, TCP or waiting for peer contexts. Optional pending is set while
 * connections or messages can still produce events. Safe at host idle points.
 * RU: Доставить события XMLSocket и LocalConnection в потоке-владельце контекста.
 * Без DNS, TCP и ожидания других контекстов. Необязательный pending показывает,
 * могут ли соединения или сообщения ещё порождать события. Вызов допустим в простое. */
FVM_API FVM_Result fvm_avm1_poll_connections(FVM_Context *, int *pending);
#ifdef __cplusplus
}
#endif
#endif

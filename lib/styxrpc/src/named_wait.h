/* Copyright (c) 2026 bhgv
 * EN: Shared readiness subscription for the two native named-channel providers.
 * RU: Общая подписка на готовность двух нативных провайдеров каналов.
 */
#ifndef STYXRPC_NAMED_WAIT_H
#define STYXRPC_NAMED_WAIT_H
#include "styxrpc/named_channel.h"


/* EN: Attach one nonblocking native wake to a pending reply. A reply that
 * became ready meanwhile signals before return. Hold state until unlisten.
 * The callback runs under the registry lock and must not enter the registry.
 * RU: Подписать неблокирующее пробуждение на ожидающий ответ. Уже готовый
 * ответ разбудит до возврата. Удерживать state до unlisten. Колбэк работает
 * под замком реестра без повторного входа. */
void styxrpc_named_listen(StyxRpcNamedEndpoint *endpoint, void (*wake)(void *), void *state);


/* EN: Detach the wake before dropping its state. On cancel, withdraw any
 * still-unmatched operation and retire its transfer pins. A paired effect stands.
 * RU: Снять пробуждение до освобождения state. При отмене снять операцию
 * без пары и её удержания. Уже выполненный обмен сохраняется. */
void styxrpc_named_unlisten(StyxRpcNamedEndpoint *endpoint, int cancel);

#endif

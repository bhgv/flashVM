/* Copyright (c) 2026 bhgv
 * EN: A qualified FlashVM interface acquired through the current VFS.
 * RU: Интерфейс FlashVM, полученный по выбранному пути текущей VFS.
 */
#ifndef DVM_FLASHVM_DEVICE_H
#define DVM_FLASHVM_DEVICE_H
#include "vfs/namespace.h"
#include "vfs/provider.h"
#include "styxrpc/messages.h"

struct StyxClient;
struct StyxFid;

#define DVM_FLASHVM_CONNECT "connect" /* Read the device declaration through ordinary VFS I/O. */
#define DVM_FLASHVM_PROFILE "disvm-flashvm 1\n" /* Exact declaration for one reusable player session. */
#define DVM_FLASHVM_PORTS "ports/" /* Ordinary forwarded exchange nodes, scoped to this device. */
#define DVM_FLASHVM_NAMED_POLL "ports/.channels" /* Optional named endpoint with resumable receives. */

/* EN: Publish the attached player and its borrowed named service in one owned VFS directory.
 * RU: Выдать подключённый плеер и его заимствованную службу имён в одном собственном каталоге VFS. */
DVM_Provider *dvm_flashvm_export(struct StyxClient *client, DVM_Provider *named);

/* EN: Acquire the visible device in group. Return its owned root and open claim,
 * or NULL with the caller's initially empty claim still empty.
 * RU: Получить видимое устройство в group. Вернуть свой корень и открытый захват
 * либо NULL, оставив исходно пустой захват вызывающего пустым. */
DVM_Provider *dvm_flashvm_select(DVM_Namespace *group, const char *path, DVM_VfsHandle *claim);

/* EN: Open one exchange at the captured device, or use the ordinary direct paired client when root is NULL.
 * RU: Открыть обмен захваченного устройства либо использовать обычный прямой клиент при root == NULL. */
StyxRpcStatus dvm_flashvm_messages(DVM_Provider *root, struct StyxClient *client, const char *name,
    const StyxRpcMessageSpec *spec, StyxRpcMessagePort **out);

/* EN: Consume the unopened forwarded file and publish a client message port on success.
 * RU: Принять неоткрытый файл устройства и выдать клиентский порт при успехе. */
StyxRpcStatus dvm_flashvm_message_fid(struct StyxClient *client, struct StyxFid *file,
    const StyxRpcMessageSpec *spec, StyxRpcMessagePort **out);

/* EN: Serve a local player over a delegated Styx export connection.
 * RU: Обслужить местный плеер по выданному соединению экспорта Styx. */
int dvm_styx_flashvm_cli(int argc, char **argv);
#endif

/* Copyright (c) 2026 bhgv
 * EN: Mount the session's named-channel service in the reverse live namespace.
 * RU: Смонтировать сервис имён каналов в живой встречной VFS.
 */
#ifndef DVM_NAMED_CHANNELS_H
#define DVM_NAMED_CHANNELS_H
#include "../vfs/resource.h"

#define DVM_NAMED_POLL "poll" /* Provider-relative node for resumable record receives. */

/* EN: Create an owned named channel service. Use a private registry when group is NULL.
 * RU: Создать собственную службу имён каналов. При group == NULL использовать частный реестр. */
DVM_Provider *dvm_named_channels_provider(DVM_Namespace *group);

/* EN: Install a private shared service for the lifetime of the paired guest group.
 * RU: Установить закрытый сервис на время жизни группы парной программы. */
int dvm_named_channels_install(DVM_Namespace *group);
#endif

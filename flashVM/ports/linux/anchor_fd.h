/* Copyright (c) 2026 bhgv
 * EN: Linux-only access to the already pinned directory identity.
 * RU: Доступ к уже закреплённому каталогу на Linux.
 */
#ifndef FVM_LINUX_ANCHOR_FD_H
#define FVM_LINUX_ANCHOR_FD_H
#include "../anchor_port.h"

int fvm_port_linux_anchor_fd(const FVM_PortAnchor *anchor);

#endif

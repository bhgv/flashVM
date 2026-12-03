/* Copyright (c) 2026 bhgv
 * EN: Borrow the directory FD used by anchored Linux filesystem integrations.
 * RU: Заимствовать FD каталога для Linux-адаптеров закреплённой файловой системы.
 */
#include "anchor_fd.h"
#include "../filesystem_anchor_posix_layout.h"


/* EN: Return the descriptor through a borrowed live anchor, or -1 for NULL.
 * RU: Вернуть дескриптор заимствованного живого каталога либо -1 для NULL. */
int fvm_port_linux_anchor_fd(const FVM_PortAnchor *anchor)
{
    return anchor ? anchor->descriptor : -1;
}

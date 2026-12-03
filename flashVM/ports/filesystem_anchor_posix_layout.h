/* Copyright (c) 2026 bhgv
 * EN: Private POSIX layout shared by the directory port and its Linux accessor.
 * RU: Закрытая схема POSIX для порта каталогов и его Linux-аксессора.
 */
#ifndef FVM_POSIX_ANCHOR_LAYOUT_H
#define FVM_POSIX_ANCHOR_LAYOUT_H


/* EN/RU: Immutable descriptor, independent from directory enumeration cursors.
 * Неизменяемый descriptor, независимый от enumeration cursors каталога. */
struct FVM_PortAnchor
{
    int confined; /* Descendant operations reject symlinks and dot-dot component traversal. */
    int descriptor; /* Owned directory FD; concurrent openat/fstatat do not change its cursor. */
};
#endif

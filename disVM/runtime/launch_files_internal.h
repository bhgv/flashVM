/* Copyright (c) 2026 bhgv
 * EN: Shared private layout of a pinned descriptor view.
 * RU: Закрытая раскладка удерживаемой таблицы дескрипторов.
 */
#ifndef DVM_LAUNCH_FILES_INTERNAL_H
#define DVM_LAUNCH_FILES_INTERNAL_H
#include "launch_files.h"


/* EN: Immutable after publication. Every positive slot owns a native pin.
 * RU: После публикации неизменяема. Каждый положительный слот удерживает ссылку. */
struct DVM_LaunchFiles
{
    unsigned references; /* Atomic ownership count through process inheritance. */
    uint64_t file_group; /* Never-reused ID for ordinary guest FD ownership. */
    DVM_Provider *vars; /* Owned explicit variable grant from the incoming launch. */
    uint32_t reserved; /* Local numbers reserved for explicit host grants. */
    uint32_t hidden; /* Explicitly absent numbers reserved in the launch view. */
    uint32_t occupied; /* Mask of mapped guest numbers. */
    unsigned char modes[DVM_LAUNCH_FD_COUNT]; /* Original access of each mapped file. */
    int slots[DVM_LAUNCH_FD_COUNT]; /* Pinned native slots; zero when absent. */
};
#endif

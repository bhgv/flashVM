/* Copyright (c) 2026 bhgv
 * EN: Shared node IDs of the standalone control tree and mixed module root.
 * RU: Общие ID узлов самостоятельного управления и корня смешанного модуля.
 */
#ifndef STYXRPC_CONTROL_INTERNAL_H
#define STYXRPC_CONTROL_INTERNAL_H
#include <stddef.h>
#include "styxrpc/control_events.h"

enum
{
    CONTROL_ROOT = 0, /* Root of the owner control files. */
    CONTROL_UPLOAD,   /* Counted write-only upload. */
    CONTROL_STATE,    /* Read snapshot, write commands. */
    CONTROL_SOURCES = 4, /* Read-only sources. ID 3 remains the executable service. */
    CONTROL_MOVIE = 5,   /* MovieClip snapshot and view control. */
    CONTROL_EVENTS = STYXRPC_CONTROL_EVENTS_QID, /* Coalesced debugger notifications, blocking read. */
    CONTROL_MOVIE_EVENTS = STYXRPC_CONTROL_MOVIE_EVENTS_QID /* Independent preview notifications. */
};
struct StyxRpcControl;
size_t styxrpc_control_file_count(const struct StyxRpcControl *);
/* EN/RU: Unwrap a mixed root's control fid / Получить внутренний fid управления. */
void *styxrpc_slot_control_cookie(void *);
#endif

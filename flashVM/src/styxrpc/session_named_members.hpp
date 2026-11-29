/* Copyright (c) 2026 bhgv
 * EN: Transparent direct member access to named cells holding data containers.
 * RU: Прозрачный доступ к непосредственным членам контейнера именованной ячейки.
 */
#ifndef FVM_NAMED_MEMBERS_HPP
#define FVM_NAMED_MEMBERS_HPP
#include "session_named_values.hpp"
#include "styxrpc/named_cell.h"

struct FVM_NamedCell
{
    FVM_NamedRoute route;                    /* Borrowed session routes in the current context. */
    StyxRpcVfsFile *lease;                   /* Owned exact lease, disposed by holder. */
    FVM_Object *holder;                      /* [GC:] Borrowed owning object, rooted by each view. */
    unsigned char token[STYXRPC_CELL_TOKEN]; /* Capability for temporary operations and forwarding. */
};


/* [ASINC] [GC:] EN: Read an owned complete frame from cell on context's current task.
 * RU: Прочитать собственный полный кадр cell из текущей задачи context. */
FVM_Result fvm_named_cell_frame(FVM_Context *context, const FVM_NamedCell &cell,
    unsigned char **frame, size_t *size);


/* [ASINC] [GC:] EN: Read cell. Give plain containers a rooted direct member view
 * when live is true. Otherwise always decode a detached value into out.
 * RU: Прочитать cell. При live дать отслеживаемое представление членов простого
 * контейнера. Иначе декодировать независимое значение в out. */
FVM_Result fvm_named_cell_value(FVM_Context *context, FVM_NamedCell &cell, bool live, FVM_Value *out);


/* [GC:] EN: Return the borrowed cell behind a member view, or NULL for ordinary values.
 * RU: Вернуть заимствованную ячейку представления членов или NULL для обычных значений. */
const FVM_NamedCell *fvm_named_member_cell(const FVM_Value &value);
#endif

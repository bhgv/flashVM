/* Copyright (c) 2026 bhgv
 * EN: Transparent direct member access to named cells holding data containers.
 * RU: Прозрачный доступ к непосредственным членам контейнера именованной ячейки.
 */
#ifndef FVM_NAMED_MEMBERS_HPP
#define FVM_NAMED_MEMBERS_HPP
#include "session_named_values.hpp"
#include "../details/string.hpp"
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


/* [ASINC] [GC:] EN: Encode the current subtree of a member view as a copied
 * value. Use route to encode and return bytes for free. FVM_NOT_FOUND means value
 * is ordinary. The root view can reuse the already encoded cell frame.
 * RU: Закодировать текущее поддерево представления по значению. Для кодирования
 * использовать route. Буфер bytes освобождается через free. FVM_NOT_FOUND
 * означает обычное значение. Для корня можно взять готовый кадр ячейки. */
FVM_Result fvm_named_member_frame(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value &value, unsigned char **bytes, size_t *size);


/* EN: Borrow value's cell, or return NULL for ordinary values.
 * RU: Заимствовать ячейку value либо вернуть NULL для обычного значения. */
FVM_NamedCell *fvm_named_member_cell(const FVM_Value &value);


/* EN: Resolve a known view path from a detached root already in out.
 * RU: Выбрать путь известного представления из независимого корня в out. */
FVM_Result fvm_named_member_select(FVM_Context *context, const FVM_Value &view, FVM_Value *out);


/* EN: Complete an alias lookup from a sampled owner, replacing value in place.
 * A bound owner has already selected the typed terminal component.
 * RU: Завершить чтение ссылки из снимка её владельца, заменив value на месте.
 * Связанный владелец уже выбрал типизированный последний ключ. */
FVM_Result fvm_named_member_ref_select(FVM_Context *context, const FVM_Object &ref, FVM_Value *value);


/* [GC:] EN: Build an AS reference from an attached cell and 1..32 borrowed keys.
 * RU: Собрать ссылку AS из подключённой ячейки и 1..32 заимствованных ключей. */
FVM_Result fvm_named_member_ref_bind(FVM_Context *context, FVM_NamedCell &cell,
    const StyxRpcCellPathKey *keys, size_t count, FVM_Value *out);


/* [GC:] EN: Encode the target on a shared view. Ordinary owners return NOT_FOUND.
 * On success caller owns frame. The binding and route stay borrowed.
 * RU: Закодировать цель на общем представлении. Обычный владелец даёт NOT_FOUND.
 * При успехе frame принадлежит вызывающему. Владелец и route заимствуются. */
FVM_Result fvm_named_member_ref_frame(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Object &ref, unsigned char **frame, size_t *size);
/* [GC:] EN: Install own-key, deletion and optional Array methods on a private view.
 * RU: Установить перечисление, удаление и при необходимости методы Array на представление. */
FVM_Result fvm_named_view_operations(FVM_Context *context, FVM_Object *view, bool array);
#endif

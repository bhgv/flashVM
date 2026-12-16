/* Copyright (c) 2026 bhgv
 * EN: Bind a local authored cell to a wire carrying its current value marker.
 * RU: Связать локальную классовую ячейку с каналом маркера текущего значения.
 */
#ifndef FVM_LOCAL_CLASS_WIRE_HPP
#define FVM_LOCAL_CLASS_WIRE_HPP
#include "local_cells.hpp"
#include <stdint.h>


/* EN: Owned native route. Callbacks serialize on a cell's operation lock and
 * may wait for transport. They must not enter AS or allocate managed objects.
 * Close may run under GC and must defer transport I/O.
 * RU: Нативный маршрут во владении ячейки. Вызовы идут под замком операций
 * и могут ждать транспорт. Вход в AS и выделение объектов VM запрещены.
 * Close может выполняться из GC и обязан отложить транспортный I/O. */
struct FVM_ClassCellWire
{
    const void *issuer; /* Exact issuing connection, kept alive by the implementation. */
    FVM_Result (*read)(FVM_ClassCellWire *, FVM_Context *, uint64_t &); /* Read marker, zero means null. */
    FVM_Result (*write)(FVM_ClassCellWire *, FVM_Context *, uint64_t); /* Set marker or report transport failure. */
    void (*close)(FVM_ClassCellWire *); /* Retire the issuer lease and free this route. */
};

typedef FVM_Result (*FVM_ClassCellOpen)(FVM_Context *, FVM_LocalCell *, const void *, uint64_t,
    FVM_ClassCellWire *&); /* Create a route for cell and current marker on issuer; publish only on success. */


/* EN: Publish cell once through open or reuse its existing route on issuer.
 * Caller retains cell while borrowing out. A different issuer returns UNSUPPORTED.
 * RU: Опубликовать cell через open или использовать его маршрут на issuer.
 * Пока используется out, вызывающий удерживает cell. Иной issuer даёт UNSUPPORTED. */
FVM_Result fvm_local_class_wire(FVM_Context *context, FVM_LocalCell &cell, const void *issuer,
                               FVM_ClassCellOpen open, FVM_ClassCellWire *&out);
#endif

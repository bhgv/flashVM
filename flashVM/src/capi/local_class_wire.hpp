/* Copyright (c) 2026 bhgv
 * EN: Bind a local authored cell to a wire carrying complete graph snapshots.
 * RU: Связать локальную классовую ячейку с каналом полных снимков графа.
 */
#ifndef FVM_LOCAL_CLASS_WIRE_HPP
#define FVM_LOCAL_CLASS_WIRE_HPP
#include "local_cells.hpp"
#include <stdint.h>
struct FVM_ClassCellSnapshot;


/* EN: Owned native route. Callbacks serialize on a cell's operation lock and
 * may wait for transport. They must not enter AS or allocate managed objects.
 * Close may run under GC and must defer transport I/O.
 * RU: Нативный маршрут во владении ячейки. Вызовы идут под замком операций
 * и могут ждать транспорт. Вход в AS и выделение объектов VM запрещены.
 * Close может выполняться из GC и обязан отложить транспортный I/O. */
struct FVM_ClassCellWire
{
    const void *issuer; /* Exact issuing connection, kept alive by the implementation. */
    FVM_Result (*read)(FVM_ClassCellWire *, FVM_Context *, FVM_ClassCellSnapshot *const *, size_t,
        FVM_ClassCellSnapshot *&); /* Match a complete approved frame or a null value. */
    FVM_Result (*write)(FVM_ClassCellWire *, FVM_Context *, const FVM_ClassCellSnapshot *, uint64_t,
        bool &); /* Publish or compare and commit a complete frame. */
    FVM_Result (*recv_offer)(FVM_ClassCellWire *, uint64_t &, unsigned char *&, size_t &); /* Consume a detached proposal. */
    void (*close)(FVM_ClassCellWire *); /* Retire the issuer lease and free this route. */
};

typedef FVM_Result (*FVM_ClassCellOpen)(FVM_Context *, FVM_LocalCell *, const void *,
    const FVM_ClassCellSnapshot *, FVM_ClassCellWire *&); /* Publish the initial snapshot and route on success. */


/* EN: Publish cell once through open or reuse its existing route on issuer.
 * Caller retains cell while borrowing out. A different issuer returns UNSUPPORTED.
 * RU: Опубликовать cell через open или использовать его маршрут на issuer.
 * Пока используется out, вызывающий удерживает cell. Иной issuer даёт UNSUPPORTED. */
FVM_Result fvm_local_class_wire(FVM_Context *context, FVM_LocalCell &cell, const void *issuer,
                               FVM_ClassCellOpen open, FVM_ClassCellWire *&out);
#endif

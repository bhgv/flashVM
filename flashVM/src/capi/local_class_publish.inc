/* Copyright (c) 2026 bhgv
 * EN: Publish an authored local cell through one stable optional native route.
 * RU: Публиковать классовую локальную ячейку через один нативный маршрут.
 */


/* EN/RU: See local_class_wire.hpp. / См. local_class_wire.hpp. */
FVM_Result fvm_local_class_wire(FVM_Context *context, FVM_LocalCell &cell, const void *issuer,
                               FVM_ClassCellOpen open, FVM_ClassCellWire *&out)
{
    if (!cell.type.plan)
    {
        return FVM_UNSUPPORTED;
    }
    ClassCellTurn turn(cell);
    if (cell.wire)
    {
        if (cell.wire->issuer != issuer)
        {
            return FVM_UNSUPPORTED;
        }
    }
    else
    {
        if (cell.snapshot)
        {
            cell.snapshot->marker = 1;
            if (!retain_snapshot(cell, cell.snapshot))
            {
                return FVM_OUT_OF_MEMORY;
            }
        }
        const FVM_Result status = open(context, &cell, issuer, cell.snapshot, cell.wire);
        if (status != FVM_OK)
        {
            release_snapshot(&cell, cell.snapshot);
            return status;
        }
        cell.latest = cell.snapshot ? 1 : 0;
        cell.approved[0] = cell.snapshot;
    }
    out = cell.wire;
    return FVM_OK;
}

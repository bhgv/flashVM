/* Copyright (c) 2026 bhgv
 * EN: Manage native leases for locally held Styx class snapshots.
 * RU: Управлять нативными арендами локальных классовых снимков Styx.
 */


/* EN: Acquire a snapshot lease while the cell remains retained. Null is a value.
 * RU: Взять аренду снимка при удержанной ячейке. Null является значением. */
static bool retain_snapshot(FVM_LocalCell &cell, FVM_ClassCellSnapshot *snapshot)
{
    if (!snapshot)
    {
        return true;
    }
    fvm_port_sync_lock(cell.lock);
    const bool available = snapshot->leases < ULONG_MAX;
    if (available)
    {
        ++snapshot->leases;
    }
    fvm_port_sync_unlock(cell.lock);
    return available;
}


/* EN: Drop one snapshot lease outside execution of AVM2 code. Cell remains retained by the caller.
 * RU: Снять аренду снимка вне исполнения AVM2. Ячейку удерживает вызывающий код. */
static void release_snapshot(FVM_LocalCell *cell, FVM_ClassCellSnapshot *snapshot)
{
    if (snapshot)
    {
        fvm_port_sync_lock(cell->lock);
        const bool last = --snapshot->leases == 0;
        fvm_port_sync_unlock(cell->lock);
        if (last)
        {
            delete snapshot;
        }
    }
}


/* EN: Install next under the data lock and retire the old store lease.
 * Caller holds the operation lock. next transfers its store lease.
 * RU: Установить next под замком данных и отпустить прежнюю аренду снимка.
 * Вызывающий удерживает замок операций. next передаёт собственную аренду. */
static void replace_snapshot(FVM_LocalCell &cell, FVM_ClassCellSnapshot *next)
{
    fvm_port_sync_lock(cell.lock);
    FVM_ClassCellSnapshot *prior = cell.snapshot;
    cell.snapshot = next;
    fvm_port_sync_unlock(cell.lock);
    release_snapshot(&cell, prior);
}


/* EN: Select the exact graph sampled through Styx, including a candidate
 * whose write may have succeeded before its acknowledgement was lost.
 * RU: Выбрать точный прочитанный по Styx граф, в том числе снимок, запись
 * которого могла завершиться до потери подтверждения. */
static FVM_Result reconcile(FVM_Context *context, FVM_LocalCell &cell)
{
    if (!cell.wire)
    {
        return FVM_OK;
    }
    FVM_ClassCellSnapshot *const candidates[] = {cell.approved[0], cell.approved[1], cell.pending};
    FVM_ClassCellSnapshot *selected = NULL;
    const FVM_Result status = cell.wire->read(cell.wire, context, candidates,
        sizeof(candidates) / sizeof(candidates[0]), selected);
    if (status != FVM_OK || selected == cell.snapshot)
    {
        return status;
    }
    if (!retain_snapshot(cell, selected))
    {
        return FVM_OUT_OF_MEMORY;
    }
    replace_snapshot(cell, selected);
    return FVM_OK;
}


/* EN: Borrow the reader list under its lock while deciding on one replacement.
 * The operation lock prevents admission until the replacement finishes.
 * RU: Проверить замену со списком держателей под его замком. Замок операций
 * не допускает новых держателей до завершения замены. */
static bool fits_readers(FVM_LocalCell &cell, const FVM_ClassCellSnapshot &copy)
{
    fvm_port_sync_lock(cell.lock);
    bool fits = true;
    for (const ClassCellReader *reader = cell.readers; reader; reader = reader->next)
    {
        if (!can_read(*reader, copy))
        {
            fits = false;
            break;
        }
    }
    fvm_port_sync_unlock(cell.lock);
    return fits;
}


/* EN: Consume the prepared snapshot. A confirmed creator write approves one
 * more graph. Keep an unacknowledged submission for later registry samples.
 * RU: Принять подготовленный снимок. Подтверждённая запись создателя допускает
 * ещё один граф. Сохранить неподтверждённую запись для последующих чтений. */
static FVM_Result write_class(FVM_Context *context, FVM_LocalCell &cell, FVM_ClassCellSnapshot *copy,
                              uint64_t revision, bool &applied)
{
    ClassCellTurn turn(cell);
    if (revision && !cell.wire)
    {
        delete copy;
        return FVM_UNSUPPORTED;
    }
    if (cell.pending)
    {
        delete copy;
        return FVM_ERROR;
    }
    if (copy && !fits_readers(cell, *copy))
    {
        delete copy;
        return FVM_NOT_FOUND;
    }
    if (cell.wire)
    {
        if (copy && cell.latest == static_cast<uint64_t>(-1))
        {
            delete copy;
            return FVM_OUT_OF_MEMORY;
        }
        if (copy)
        {
            copy->marker = ++cell.latest;
        }
        bool committed = false;
        const FVM_Result status = cell.wire->write(cell.wire, context, copy, revision, committed);
        if (status != FVM_OK)
        {
            if (status == FVM_ERROR)
            {
                cell.pending = copy;
            }
            else
            {
                delete copy;
            }
            return status;
        }
        if (!committed)
        {
            delete copy;
            applied = false;
            return FVM_OK;
        }
        if (copy)
        {
            ++copy->leases; /* The new snapshot still has no other holders. */
            release_snapshot(&cell, cell.approved[1]);
            cell.approved[1] = cell.approved[0];
            cell.approved[0] = copy;
        }
    }
    replace_snapshot(cell, copy);
    applied = true;
    return FVM_OK;
}


/* EN: A holder must be able to restore every frame the registry may select.
 * RU: Держатель должен уметь восстановить любой кадр, доступный реестру. */
static bool reader_ready(const FVM_LocalCell &cell, const ClassCellReader &reader)
{
    return (!cell.snapshot || can_read(reader, *cell.snapshot)) &&
        (!cell.approved[0] || can_read(reader, *cell.approved[0])) &&
        (!cell.approved[1] || can_read(reader, *cell.approved[1])) &&
        (!cell.pending || can_read(reader, *cell.pending));
}



/* EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_recv_offer(FVM_LocalCell &cell, uint64_t &revision,
                                    unsigned char *&frame, size_t &size)
{
    if (!cell.type.plan)
    {
        return FVM_UNSUPPORTED;
    }
    ClassCellTurn turn(cell);
    return cell.wire && cell.wire->recv_offer ?
        cell.wire->recv_offer(cell.wire, revision, frame, size) : FVM_UNSUPPORTED;
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_commit_offer(FVM_Context *context, FVM_LocalCell &cell,
                                      uint64_t revision, const FVM_Value &value, bool &applied)
{
    if (!revision || !cell.type.plan || fvm_is_variable_ref(&value) ||
        fvm_validate_value(context, &value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ClassCellSnapshot *copy = NULL;
    const FVM_Result encoded = fvm_class_cell_encode(context, cell.type, value, copy);
    if (encoded != FVM_OK)
    {
        return encoded;
    }
    const FVM_Result written = write_class(context, cell, copy, revision, applied);
    return written == FVM_NOT_FOUND ? fvm_class_cell_missing_plan(context) : written;
}


/* EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_published_ids(FVM_LocalCell &cell, FVM_ClassCellPlanSet &ids)
{
    if (!cell.type.plan)
    {
        return FVM_NOT_FOUND;
    }
    ClassCellTurn turn(cell);
    if (!cell.wire)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_ClassCellSnapshot *const history[] = {cell.approved[0], cell.approved[1], cell.pending};
    for (size_t i = 0; i < sizeof(history) / sizeof(history[0]); ++i)
    {
        const FVM_ClassCellSnapshot *copy = history[i];
        if (copy)
        {
            for (size_t j = 0; j < copy->plans.size(); ++j)
            {
                ids[copy->plans[j]] = true;
            }
        }
    }
    return FVM_OK;
}

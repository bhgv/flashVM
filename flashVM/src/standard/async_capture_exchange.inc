/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage and apply versioned binding changes on the participant's own heap.
 * RU: Подготовить и применить версии привязок в куче участника обмена.
 */

/* EN: Borrow participant-local cells and stage the next native publication.
 * RU: Заимствовать локальные ячейки участника и подготовить следующую публикацию. */
struct CaptureExchange
{
    CaptureValue local[FVM_ASYNC_CAPTURE_SLOTS]; /* Current slot representations. */
    CaptureValue staged[FVM_ASYNC_CAPTURE_SLOTS]; /* Allocated before changing any slot. */
    const CaptureValue *incoming[FVM_ASYNC_CAPTURE_SLOTS]; /* Borrowed only with the lock held. */
    FVM_Value *cells[FVM_ASYNC_CAPTURE_SLOTS]; /* Borrowed from the calling context's rooted objects. */
    unsigned long versions[FVM_ASYNC_CAPTURE_SLOTS]; /* Accepted remote revisions for callbacks. */

    CaptureExchange()
    {
        for (unsigned i = 0; i < FVM_ASYNC_CAPTURE_SLOTS; ++i)
        {
            incoming[i] = 0;
            cells[i] = 0;
            versions[i] = 0;
        }
    }
};


/* [GC:] EN: Read local data before taking the shared native lock.
 * RU: Снять локальные данные перед захватом общего нативного замка. */
static FVM_Result snapshot_bindings(FVM_Context *context, const FVM_AsyncCapture *capture, FVM_Object *worker,
                                    CaptureExchange &exchange)
{
    for (unsigned i = 0; i < capture->count; ++i)
    {
        const CaptureSlot &slot = capture->slots[i];
        exchange.cells[i] = cell(worker ? worker : slot.owner, slot.name);
        if (!exchange.cells[i])
        {
            return FVM_NOT_FOUND;
        }
        FVM_Result status = encode(context, *exchange.cells[i], exchange.local[i].wire);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (unsigned i = 0; i < capture->count; ++i)
    {
        exchange.local[i].aliases = aliases(exchange.cells, capture->count, i);
    }
    return FVM_OK;
}


/* EN: Admit one complete exchange without writing a cell or consuming an offer.
 * RU: Проверить весь обмен без записи в ячейки или снятия публикаций. */
static FVM_Result admit_transfer(FVM_AsyncCapture *capture, bool worker, bool receive, CaptureExchange &exchange)
{
    for (unsigned i = 0; i < capture->count; ++i)
    {
        CaptureSlot &slot = capture->slots[i];
        const CaptureValue &local = exchange.local[i];
        if (worker)
        {
            const CaptureValue &baseline = slot.accepted ? slot.offered : slot.seen;
            if (!equal(slot.published, baseline) && !equal(slot.published, local))
            {
                if (!equal(local, baseline))
                {
                    capture->conflict = true;
                    return FVM_ERROR;
                }
                exchange.incoming[i] = &slot.published;
            }
            exchange.staged[i] = slot.published;
        }
        else if (slot.pending)
        {
            if (!equal(local, slot.published) && !equal(local, slot.offered))
            {
                capture->conflict = true;
                return FVM_ERROR;
            }
            if (receive)
            {
                exchange.staged[i] = slot.offered;
                if (!equal(local, slot.offered))
                {
                    exchange.incoming[i] = &slot.offered;
                }
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Reuse a matching peer already present locally or materialized in this batch.
 * RU: Переиспользовать подходящий корень из локальных ячеек или из текущего пакета. */
static FVM_Result restore_binding(FVM_Context *context, unsigned count, unsigned index,
                                  const CaptureExchange &exchange, FVM_Value *roots)
{
    const CaptureValue &incoming = *exchange.incoming[index];
    FVM_Value &value = roots[2 * index + 1];
    roots[2 * index] = *exchange.cells[index];
    for (unsigned i = 0; i < count; ++i)
    {
        if (i == index || !(incoming.aliases & (1U << i)))
        {
            continue;
        }
        if (i < index && exchange.incoming[i] && equal(incoming, *exchange.incoming[i]))
        {
            value = roots[2 * i + 1];
            return FVM_OK;
        }
        if (!exchange.incoming[i] && equal(incoming, exchange.local[i]))
        {
            value = *exchange.cells[i];
            return FVM_OK;
        }
    }
    return fvm_value_deserialize(context, incoming.wire.begin(), incoming.wire.size(), &value);
}


/* [GC:] EN: Commit an admitted transfer without allocating or invoking script.
 * RU: Применить проверенный обмен без аллокаций и выполнения программы. */
static void commit_transfer(FVM_AsyncCapture *capture, bool worker, bool receive,
                            CaptureExchange &exchange, const FVM_Value *roots)
{
    bool wake = false;
    bool offer = false;
    for (unsigned i = 0; i < capture->count; ++i)
    {
        CaptureSlot &slot = capture->slots[i];
        if (exchange.incoming[i])
        {
            *exchange.cells[i] = roots[2 * i + 1];
        }
        if (worker)
        {
            slot.seen.swap(exchange.staged[i]);
            const bool pending = !exchange.incoming[i] && !equal(exchange.local[i], slot.seen);
            if (pending)
            {
                offer |= !slot.pending || !equal(slot.offered, exchange.local[i]);
                slot.offered.swap(exchange.local[i]);
            }
            slot.pending = pending;
            slot.accepted = false;
        }
        else if (receive && slot.pending)
        {
            slot.published.swap(exchange.staged[i]);
            slot.pending = false;
            slot.accepted = true;
            ++slot.version;
        }
        else if (!receive && !slot.pending && !equal(exchange.local[i], slot.published))
        {
            slot.published.swap(exchange.local[i]);
            ++slot.version;
            wake = true;
        }
        if (exchange.incoming[i])
        {
            exchange.versions[i] = slot.version;
        }
    }
    if (wake)
    {
        ++capture->wake_version;
        fvm_port_sync_signal_all(capture->sync);
    }
    if (offer && capture->notify)
    {
        capture->notify(capture->notify_state);
    }
}


/* [GC:] EN: Exchange at one boundary. Schedule change callbacks after releasing the lock.
 * RU: Обменяться на одной границе. Планировать колбэки изменений после снятия замка. */
static FVM_Result exchange(FVM_Context *context, FVM_AsyncCapture *capture, FVM_Object *worker,
                           bool receive, unsigned long writer)
{
    if (!capture)
    {
        return FVM_OK;
    }
    try
    {
        CaptureExchange transfer;
        FVM_Result status = snapshot_bindings(context, capture, worker, transfer);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_ExecutionRoots roots(context, capture->count * 2);
        {
            Lock lock(capture->sync);
            if (capture->conflict)
            {
                return FVM_ERROR;
            }
            status = admit_transfer(capture, worker != 0, receive, transfer);
            if (status != FVM_OK)
            {
                return status;
            }
            for (unsigned i = 0; i < capture->count; ++i)
            {
                if (transfer.incoming[i])
                {
                    status = restore_binding(context, capture->count, i, transfer, roots.values.begin());
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                }
            }
            commit_transfer(capture, worker != 0, receive, transfer, roots.values.begin());
        }
        for (unsigned i = 0; i < capture->count; ++i)
        {
            if (transfer.versions[i])
            {
                if (!worker && receive)
                {
                    ++context->async_publications;
                }
                CaptureSlot &slot = capture->slots[i];
                status = fvm_async_observer_publish(context, worker ? worker : slot.owner,
                    slot.name.c_str(), &roots.values[2 * i], writer, transfer.versions[i]);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

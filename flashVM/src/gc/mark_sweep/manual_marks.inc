/* Copyright (c) 2027 bhgv
 * [GC:] EN: Apply marks produced from an explicit complete snapshot.
 * RU: Применять метки полного ручного снимка.
 */


/* [GC:] EN: Apply certified row marks. No live edge traversal is needed.
 * RU: Применить точные метки записей без обхода живых ссылок. */
static void apply_manual_marks(FVM_Context *context, const FVM_GCGraph &graph)
{
    for (size_t i = 0; i < graph.count; ++i)
    {
        context->objects[i]->gc_marked = true;
    }
    for (size_t i = 0; i < graph.candidates.size(); ++i)
    {
        context->objects[graph.candidates[i]]->gc_marked = false;
    }
}


/* [GC:] EN: After callbacks, classify a fresh complete snapshot on the worker
 * before changing owner marks. Transfer the graph to the retirement batch
 * even on failure. Failure aborts sweep and preserves the heap.
 * RU: После колбэков классифицировать новый полный снимок в потоке GC.
 * Передать граф в пакет освобождения даже при отказе. При ошибке не
 * менять метки и не освобождать кучу. */
static void manual_remark(FVM_Context *context, FVM_StringGCPlan &strings, FVM_GCRetirement &batch,
    size_t newborn, bool preserve)
{
    FVM_GCGraph *fresh = fvm_gc_trace_manual(context, false, newborn, preserve);
    fresh->next = batch.snapshot;
    batch.snapshot = fresh;
    if (fresh->result != FVM_OK)
    {
        throw std::bad_alloc();
    }
    strings.merge_marks(fresh->string_marks, preserve);
    apply_manual_marks(context, *fresh);
}



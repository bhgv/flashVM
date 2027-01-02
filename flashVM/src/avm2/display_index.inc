/* Copyright (c) 2027 bhgv
 * EN: Resolve a direct child's painter index.
 * RU: Находить индекс прямого потомка в порядке отрисовки.
 */

/* EN: Resolve a direct child's order index, charging the scan to the calling frame.
 * RU: Найти индекс непосредственного потомка с учётом бюджета вызывающего кадра. */
FVM_Result child_index(FVM_Object &clip, FVM_Object &child, const FVM_Object &table, const Order &order,
                       FVM_ExecutionWorkScope &work, size_t &index)
{
    if (parent(&child) == &clip)
    {
        for (size_t i = 0; i < order.size(); ++i)
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (at(table, order, i) == &child)
            {
                index = i;
                return FVM_OK;
            }
        }
    }
    return raise_error(clip.owner, NativeArgumentError, "DisplayObject is not a child of this container",
        FVM_AVM2_DISPLAY_NOT_CHILD);
}

/* [GC:] EN: Read a borrowed child's index through the current painter order.
 * The native lookup runs without allocating argument storage or invoking guest code.
 * RU: Прочитать индекс удерживаемого потомка из текущего порядка отрисовки.
 * Нативный поиск выполняется без выделения массива аргументов и вызова скрипта. */
FVM_Result read_child_index(FVM_Object &container, FVM_Object &child, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *table = 0;
    FVM_Result status = fvm_movieclip_scene_children(&container, &table);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t index;
    status = fvm_pointer::cached_child_index(container, child, *table, work, index);
    if (status == FVM_NOT_FOUND)
    {
        Order order;
        status = fvm_scene_order::read(*table, order, work);
        if (status == FVM_OK)
        {
            status = child_index(container, child, *table, order, work, index);
        }
    }
    if (status == FVM_OK)
    {
        fvm_value_number(&out, static_cast<double>(index));
    }
    return status;
}

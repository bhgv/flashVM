# Copyright (c) 2027 bhgv
# EN: Heap ordering for one ranked directory read; metadata remains in the VFS service.
# RU: Упорядочивание записей в куче. Метаданные остаются в службе VFS.


# EN: Compare exact names to break ties. Keep folders first even in
# descending order. The low bit reverses the requested primary column.
# RU: При равенстве сравнивать имена. Каталоги всегда идут первыми.
# Младший бит меняет направление основного столбца.
viewerearlier(a, b: ref ViewerItem, order: int): int
{
    if (a.folder != b.folder) {
        return a.folder;
    }
    reverse := order & 1;
    case order >> 1 {
    0 =>
        if (a.name != b.name) {
            return (a.name < b.name) != reverse;
        }
    1 =>
        if (a.kind != b.kind) {
            return (a.kind < b.kind) != reverse;
        }
    2 =>
        if (!a.folder && a.size != b.size) {
            return (a.size < b.size) != reverse;
        }
    3 =>
        if (a.stamp != b.stamp) {
            return (a.stamp < b.stamp) != reverse;
        }
    }
    return a.name < b.name;
}


# EN: Restore the max heap after replacing its root with item.
# Only the first count elements belong to this request.
# RU: Восстановить кучу после замены корня элементом item.
# Текущему запросу принадлежат первые count элементов.
viewersift(heap: array of ref ViewerItem, count, order: int, item: ref ViewerItem)
{
    pos := 0;
    for (;;) {
        child := 2*pos+1;
        if (child >= count) {
            break;
        }
        if (child+1 < count && viewerearlier(heap[child], heap[child+1], order)) {
            child++;
        }
        if (!viewerearlier(item, heap[child], order)) {
            break;
        }
        heap[pos] = heap[child];
        pos = child;
    }
    heap[pos] = item;
}


# EN: Keep the smallest len heap entries from all batches, returning new count.
# RU: Сохранить первые len heap записей из всех порций, вернуть новое число.
viewerretain(heap: array of ref ViewerItem, count, order: int, item: ref ViewerItem): int
{
    if (count == len heap) {
        if (viewerearlier(item, heap[0], order)) {
            viewersift(heap, count, order, item);
        }
        return count;
    }
    pos := count;
    while (pos > 0) {
        parent := (pos-1)/2;
        if (!viewerearlier(heap[parent], item, order)) {
            break;
        }
        heap[pos] = heap[parent];
        pos = parent;
    }
    heap[pos] = item;
    return count+1;
}

/* Copyright (c) 2027 bhgv
 * [GC:] EN: Reuse recently freed payload spans, including file snapshots
 * and record buffers, without moving live objects or reserving any space.
 * RU: Переиспользовать недавно освобождённые блоки снимков и записей
 * без перемещения живых объектов и резервирования места.
 */
#define DVM_POOL_LARGE_MIN (64UL * 1024UL) /* EN/RU: Aligned span in bytes / полный размер блока в байтах. */


/* [GC:] EN: Remember a free block under pool->sync. Prefer an empty slot,
 * then replace the smallest entry only if the new span is at least as large.
 * The regular cursor can still use any block. No payload reads or allocation.
 * RU: Под pool->sync запомнить свободный блок. Сначала занять пустой слот,
 * затем заменить самый маленький блок равным или большим. Обычный поиск
 * по-прежнему видит все блоки. Память не выделять, содержимое не читать. */
static void large_remember(Pool *pool, Bhdr *block)
{
    unsigned slot = 0;
    for (unsigned i = 0; i < DVM_POOL_LARGE_SLOTS; ++i)
    {
        if (!pool->large[i])
        {
            pool->large[i] = block;
            return;
        }
        if (pool->large[i]->size < pool->large[slot]->size)
        {
            slot = i;
        }
    }
    if (block->size >= pool->large[slot]->size)
    {
        pool->large[slot] = block;
    }
}


/* [GC:] EN: Find an exact span for need bytes under the pool lock. Return
 * a borrowed free header or nil for the normal next-fit search.
 * RU: Под замком найти свободный блок ровно на need байт. При отсутствии
 * подходящего заголовка вернуть nil для обычного поиска от курсора. */
static Bhdr *large_match(Pool *pool, ulong need)
{
    if (need >= DVM_POOL_LARGE_MIN)
    {
        for (unsigned i = 0; i < DVM_POOL_LARGE_SLOTS; ++i)
        {
            Bhdr *block = pool->large[i];
            if (block && block->size == need && block->magic == MAGIC_F)
            {
                return block;
            }
        }
    }
    return nil;
}


/* [GC:] EN: Forget the selected header before any allocation or split,
 * including small requests satisfied by ordinary search. Caller owns pool->sync.
 * RU: До выделения или разделения блока убрать его заголовок из подсказок,
 * в том числе при обычном поиске для мелкого запроса. Вызывающий держит pool->sync. */
static void large_forget(Pool *pool, Bhdr *block)
{
    if (block->size >= DVM_POOL_LARGE_MIN)
    {
        for (unsigned i = 0; i < DVM_POOL_LARGE_SLOTS; ++i)
        {
            if (pool->large[i] == block)
            {
                pool->large[i] = nil;
                return;
            }
        }
    }
}

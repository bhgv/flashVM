/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish capture roots at stable native registration map slots.
 * RU: Публиковать корни захватов в стабильных ячейках нативных регистраций.
 */
#ifndef FVM_GC_NATIVE_REGISTRY_HPP
#define FVM_GC_NATIVE_REGISTRY_HPP
#include "reference_pages.hpp"


/* [GC:] EN: Publish the current root at slot, or retract it before erasing.
 * Relative aligned addresses stay small for neighbouring map records.
 * RU: Опубликовать корень в slot или снять его перед удалением записи.
 * Относительные адреса соседних записей не раздувают индекс. */
inline void fvm_gc_registry_root(FVM_GCReferencePages &pages, const void *slot, FVM_Object *root)
{
    const size_t address = reinterpret_cast<size_t>(slot) / sizeof(void *);
    const size_t base = reinterpret_cast<size_t>(&pages) / sizeof(void *);
    const size_t key = address >= base ? 2 * (address - base) : 2 * (base - address) - 1;
    const FVM_GCReferences value = {root, 0, 0};
    pages.store(key, value);
}


/* [GC:] EN: Build a replacement projection on a completed registry swap.
 * A failed mirror falls back to the authoritative map and leaves installation intact.
 * RU: Пересобрать проекцию после замены таблицы регистраций. При нехватке
 * памяти используется исходная таблица, установка сохраняется. */
template <class Table>
void fvm_gc_registry_rebuild(FVM_GCReferencePages &pages, const Table &table)
{
    pages.clear();
    for (const typename Table::entry *item = table.read_entries(); item; item = item->next)
    {
        if (item->second.root)
        {
            fvm_gc_registry_root(pages, &item->second, item->second.root);
        }
    }
}
#endif

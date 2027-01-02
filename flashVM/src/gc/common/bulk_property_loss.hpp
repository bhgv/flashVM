/* Copyright (c) 2027 bhgv
 * [GC:] EN: Account for ownership loss at explicit live table transactions.
 * RU: Учитывать потерю владения при явных транзакциях живых таблиц.
 */
#ifndef FVM_GC_BULK_PROPERTY_LOSS_HPP
#define FVM_GC_BULK_PROPERTY_LOSS_HPP
#include "../../core/runtime.hpp"
#include "reference_pages.hpp"


/* [GC:] EN: Charge only entries in a live owner table actually being removed.
 * Do not use for detached worker storage or discarded uncommitted staging.
 * No allocation, callbacks or heap walk; compare through read-only entries.
 * RU: Учесть только удаляемые записи живой таблицы владельца.
 * Не применять к отсоединённому хранилищу сборщика или черновикам.
 * Без выделений, callback и обхода кучи; читать неизменяемые записи. */
template <class Table>
inline void fvm_gc_clear_owned_table(FVM_Context *context, Table &table)
{
    for (const typename Table::entry *entry = table.read_entries(); entry; entry = entry->next)
    {
        fvm_gc_note_loss(context->gc_background.loss_debt, entry->second, 0, context);
    }
    table.clear();
}


/* [GC:] EN: Commit a previously validated table replacement. Equal edges at
 * the same key incur no debt. The staged table is no longer a persistent
 * root after publication; a possible loss does not imply immediate death.
 * RU: Опубликовать проверенную замену таблицы. Те же ссылки под тем же
 * ключом не учитываются. Черновая таблица уже не постоянный корень;
 * возможная потеря не означает немедленную смерть. */
template <class Table, class Replacement>
inline void fvm_gc_swap_owned_table(FVM_Context *context, Table &table, Replacement &replacement)
{
    for (const typename Table::entry *entry = table.read_entries(); entry; entry = entry->next)
    {
        const typename Replacement::entry *next = replacement.get_entry(entry->first);
        fvm_gc_note_loss(context->gc_background.loss_debt, entry->second,
            next ? &next->second : 0, context);
    }
    table.swap(replacement);
}
#endif

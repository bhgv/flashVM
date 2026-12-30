/* Copyright (c) 2026 bhgv
 * EN: Coordinate indexed and named data insertion order on AVM1 Arrays.
 * RU: Согласовывать порядок вставки индексированных и именованных данных Array в AVM1.
 */
#ifndef FVM_ARRAY_MEMBER_ORDER_HPP
#define FVM_ARRAY_MEMBER_ORDER_HPP /* Private Array order definitions. */
#include "../core/runtime.hpp"
#include "../core/property_key.hpp"
#include "base_state.hpp"
#include <algorithm>


/* EN: Borrow one data key while the owning Array remains unchanged.
 * RU: Заимствовать ключ, пока массив-владелец неизменен. */
struct FVM_ArrayMemberOrder
{
    uint64_t rank;                  /* Insertion number, or zero for an untracked slot. */
    size_t storage_position;        /* Position in indexed-then-named storage order. */
    const fvm_detail::string *name; /* Borrowed named key, or null for an index. */
    unsigned long index;           /* Numeric key if name is null. */


    /* EN: Sort by insertion rank, then place untracked built-ins in storage order.
     * RU: Упорядочить по номеру вставки, затем добавить встроенные имена в порядке таблиц. */
    bool operator<(const FVM_ArrayMemberOrder &other) const
    {
        if (rank != other.rank)
        {
            return rank && (!other.rank || rank < other.rank);
        }
        return storage_position < other.storage_position;
    }
};


/* EN: Bind Array's tables to one counter after installing its built-ins or restoring stored entries.
 * RU: Связать таблицы Array с одним счётчиком после установки встроенных членов или восстановления записей. */
inline void fvm_array_track_member_order(FVM_Object *array, size_t position = 0)
{
    array->indexed.track_insertions(&array->array_insertion_order);
    array->properties.track_insertions(&array->array_insertion_order);
    array->methods.track_insertions(&array->array_insertion_order);
    array->accessors.track_insertions(&array->array_insertion_order);
    array->array_insertion_order = position;
}


/* EN: Assign ranks in restored storage order, advancing position across tables.
 * RU: Назначить номера в порядке хранения, продолжая счёт между таблицами. */
template <class Entries>
void fvm_array_restore_table_order(Entries &table, size_t &position)
{
    for (typename Entries::iterator entry = table.begin();
         entry != table.end();
         ++entry)
    {
        entry->insertion_order = ++position;
    }
}


/* EN: Start tracking a restored Array. The portable graph stores the tables separately.
 * RU: Начать отслеживать восстановленный массив. В переносимом графе таблицы записаны отдельно. */
inline void fvm_array_restore_member_order(FVM_Object *array)
{
    size_t position = 0;
    fvm_array_restore_table_order(array->indexed, position);
    fvm_array_restore_table_order(array->properties, position);
    fvm_array_restore_table_order(array->methods, position);
    fvm_array_restore_table_order(array->accessors, position);
    fvm_array_track_member_order(array, position);
}


/* EN: Append keys from one named table using borrowed member names.
 * RU: Добавить ключи одной таблицы, заимствуя имена. */
template <class Entries>
void fvm_array_named_members(const Entries &table,
                             fvm_detail::vector<FVM_ArrayMemberOrder> &slots)
{
    for (const typename Entries::entry *entry = table.read_entries();
         entry;
         entry = entry->next)
    {
        FVM_ArrayMemberOrder slot = {entry->insertion_order, slots.size(), &entry->first, 0};
        slots.push_back(slot);
    }
}


/* EN: Snapshot Array keys, oldest first. Borrow names without invoking getters.
 * RU: Собрать ключи Array от старых к новым. Имена заимствуются без вызова геттеров. */
inline void fvm_array_sorted_members(const FVM_Object *array, fvm_detail::vector<FVM_ArrayMemberOrder> &slots)
{
    slots.reserve(array->indexed.size() + array->properties.size() + array->methods.size() + array->accessors.size());
    for (const FVM_GCPropertyValues<unsigned long>::entry *entry = array->indexed.read_entries();
         entry;
         entry = entry->next)
    {
        FVM_ArrayMemberOrder slot = {entry->insertion_order, slots.size(), 0, entry->first};
        slots.push_back(slot);
    }
    fvm_array_named_members(array->properties, slots);
    fvm_array_named_members(array->methods, slots);
    fvm_array_named_members(array->accessors, slots);
    if (slots.size() > 1)
    {
        std::sort(slots.begin(), slots.end());
    }
}


/* EN: Recognize the original indexed-then-named order without allocating a snapshot.
 * RU: Определить обычный порядок «индексы, затем имена» без выделения снимка. */
template <class Entries>
bool fvm_array_ordered_table(const Entries &table, uint64_t &previous)
{
    for (const typename Entries::entry *entry = table.read_entries(); entry; entry = entry->next)
    {
        const uint64_t rank = entry->insertion_order ? entry->insertion_order : (uint64_t)-1;
        if (rank < previous)
        {
            return false;
        }
        previous = rank;
    }
    return true;
}


/* EN: Test whether Array keys already follow their physical table order.
 * RU: Проверить, совпадает ли порядок вставки ключей Array с порядком таблиц. */
inline bool fvm_array_grouped_members(const FVM_Object *array)
{
    uint64_t previous = 0;
    return fvm_array_ordered_table(array->indexed, previous) && fvm_array_ordered_table(array->properties, previous) &&
           fvm_array_ordered_table(array->methods, previous) && fvm_array_ordered_table(array->accessors, previous);
}


/* EN: Recover the rank of an existing own Array name before replacing its storage type.
 * RU: Найти номер собственного имени Array до замены вида хранения. */
inline uint64_t fvm_array_member_position(const FVM_Object *object, const fvm_detail::string &name)
{
    if (object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return 0;
    }
    if (object->properties.get(name))
    {
        return object->properties.insertion_order(name);
    }
    const fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator accessor = object->accessors.find(name);
    if (accessor != object->accessors.end())
    {
        return accessor->insertion_order;
    }
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator method = object->methods.find(name);
    if (method != object->methods.end())
    {
        return method->insertion_order;
    }
    unsigned long index = 0;
    if (fvm_property_terminated(name) && fvm_as_index(name.c_str(), &index))
    {
        return object->indexed.insertion_order(index);
    }
    return 0;
}

#endif

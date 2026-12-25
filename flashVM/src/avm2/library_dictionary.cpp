/* Copyright (c) 2026 bhgv
 * [GC:] EN: Map typed keys to rooted values with optional weak object identities.
 * RU: Сопоставлять типизированные ключи с удерживаемыми значениями и слабыми ссылками на объекты.
 */
#include "library_dictionary.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/debug_snapshot.h"
#include "../gc/common/weak_object.hpp"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long FirstEntry = LibrarySecond; /* Indices before this hold the class tag and weak flag. */


/* EN: Release the non-owning object key handle. / RU: Освободить слабую ссылку ключа. */
void release_key(void *weak)
{
    delete static_cast<FVM_WeakObjectRef *>(weak);
}


/* [GC:] EN: Resolve a stored key, returning undefined for a retired weak key.
 * RU: Прочитать сохранённый ключ, возвращая undefined для освобождённого слабого ключа. */
bool key_of(FVM_Object &entry, FVM_Value &key)
{
    if (entry.release_resource == release_key)
    {
        FVM_Object *object_key = static_cast<FVM_WeakObjectRef *>(entry.resource)->get();
        key = object(object_key);
        return object_key != 0;
    }
    key = load_slot(&entry, 0);
    return true;
}


/* EN: Compare typed keys by value for scalars or by identity for objects.
 * RU: Сравнить скалярные ключи по значению, а объектные по идентичности. */
bool same(const FVM_Value &a, const FVM_Value &b)
{
    if (a.type != b.type)
    {
        return false;
    }
    switch (a.type)
    {
    case FVM_VALUE_OBJECT:
        return a.object == b.object;
    case FVM_VALUE_BOOLEAN:
        return a.boolean == b.boolean;
    case FVM_VALUE_NUMBER:
        return a.number == b.number || (a.number != a.number && b.number != b.number);
    case FVM_VALUE_STRING:
    {
        const size_t size = fvm_value_string_size(&a);
        return size == fvm_value_string_size(&b) && (!size || !std::memcmp(a.string, b.string, size));
    }
    default:
        return true;
    }
}


/* EN: Find a live key among private entry indices, or return the size sentinel.
 * RU: Найти живой ключ среди закрытых записей либо вернуть признак отсутствия. */
unsigned long find(FVM_Object &dictionary, const FVM_Value &key)
{
    for (Slots::const_iterator it = dictionary.indexed.begin(); it != dictionary.indexed.end(); ++it)
    {
        if (it->first >= FirstEntry)
        {
            FVM_Value stored;
            if (key_of(*it->second.object, stored) && same(key, stored))
            {
                return it->first;
            }
        }
    }
    return 0;
}


/* [GC:] EN: Install a pair in free_slot using the caller's validated key and
 * managed value retained. A weak object key never becomes a strong pair edge.
 * RU: Записать в free_slot проверенный key и управляемое значение retained.
 * Слабый объектный ключ не создаёт сильной ссылки из пары. */
FVM_Result publish(FVM_Object &dictionary, unsigned long free_slot, const FVM_Value &key, const FVM_Value &retained)
{
    FVM_Context *context = dictionary.owner;
    FVM_Object *entry = 0;
    FVM_Result result = fvm_object_create(context, &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, entry);
    entry->indexed[1] = retained;
    if (load_slot(&dictionary, LibraryFirst).boolean && key.type == FVM_VALUE_OBJECT)
    {
        /* [GC:] EN: The private pair owns the handle and the dependent value.
         * Never erase the dictionary slot here, as it may have been reused.
         * RU: Закрытая пара владеет ссылкой и зависимым значением. Ячейку
         * словаря трогать нельзя, она уже может принадлежать другой паре. */
        FVM_WeakObjectRef *weak = new (std::nothrow) FVM_WeakObjectRef(*key.object, entry, 1);
        if (!weak)
        {
            return FVM_OUT_OF_MEMORY;
        }
        entry->resource = weak;
        entry->release_resource = release_key;
    }
    else
    {
        FVM_Value managed = key;
        result = fvm_native_result(context, FVM_OK, &managed);
        if (result != FVM_OK)
        {
            return result;
        }
        entry->indexed[0] = managed;
    }
    dictionary.indexed[free_slot] = object(entry);
    return FVM_OK;
}
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
bool dictionary_value(FVM_Context *context, const FVM_Value &value)
{
    return library_value_id(context, value) == NativeDictionary;
}


/* [GC:] EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
FVM_Result dictionary_read(FVM_Object &dictionary, const FVM_Value &key, FVM_Value &out, bool &present)
{
    const unsigned long slot = find(dictionary, key);
    present = slot != 0;
    if (present)
    {
        out = load_slot(load_object(&dictionary, slot), 1);
    }
    else
    {
        fvm_value_undefined(&out);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
FVM_Result dictionary_write(FVM_Object &dictionary, const FVM_Value &key, const FVM_Value &value)
{
    FVM_Context *context = dictionary.owner;
    if (fvm_validate_value(context, &key) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value retained = value;
    FVM_Result result = fvm_native_result(context, FVM_OK, &retained);
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned long existing = find(dictionary, key);
    if (existing)
    {
        load_object(&dictionary, existing)->indexed[1] = retained;
        return FVM_OK;
    }
    unsigned long free_slot = 0;
    for (unsigned long i = FirstEntry; i < FirstEntry + FVM_AVM2_DICTIONARY_ENTRY_LIMIT && !free_slot; ++i)
    {
        FVM_Object *entry = load_object(&dictionary, i);
        FVM_Value ignored;
        if (!entry || !key_of(*entry, ignored))
        {
            free_slot = i;
        }
    }
    if (!free_slot)
    {
        return FVM_UNSUPPORTED;
    }
    return publish(dictionary, free_slot, key, retained);
}


/* [GC:] EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
FVM_Result dictionary_append(FVM_Object &dictionary, size_t count, const FVM_Value &key, const FVM_Value &value)
{
    if (count >= FVM_AVM2_DICTIONARY_ENTRY_LIMIT || dictionary.indexed.size() != FirstEntry + count ||
        fvm_validate_value(dictionary.owner, &key) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long slot = FirstEntry + static_cast<unsigned long>(count);
    if (dictionary.indexed.find(slot) != dictionary.indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value retained = value;
    const FVM_Result result = fvm_native_result(dictionary.owner, FVM_OK, &retained);
    return result == FVM_OK ? publish(dictionary, slot, key, retained) : result;
}


/* [GC:] EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
bool dictionary_pair(const FVM_Value &entry, FVM_Value &key, FVM_Value &value)
{
    if (entry.type != FVM_VALUE_OBJECT || !entry.object || !key_of(*entry.object, key))
    {
        return false;
    }
    value = load_slot(entry.object, 1);
    return true;
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
void dictionary_erase(FVM_Object &dictionary, const FVM_Value &key)
{
    const unsigned long slot = find(dictionary, key);
    if (slot)
    {
        dictionary.indexed.erase(slot);
    }
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
size_t dictionary_next(FVM_Object &dictionary, size_t cursor)
{
    for (size_t i = cursor < FirstEntry ? FirstEntry : cursor + 1; i < FirstEntry + FVM_AVM2_DICTIONARY_ENTRY_LIMIT; ++i)
    {
        FVM_Object *entry = load_object(&dictionary, static_cast<unsigned long>(i));
        FVM_Value key;
        if (entry && key_of(*entry, key))
        {
            return i;
        }
    }
    return 0;
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
FVM_Value dictionary_element(FVM_Object &dictionary, size_t cursor, bool value)
{
    FVM_Value result;
    fvm_value_undefined(&result);
    FVM_Object *entry = load_object(&dictionary, static_cast<unsigned long>(cursor));
    if (entry && key_of(*entry, result))
    {
        return value ? load_slot(entry, 1) : result;
    }
    fvm_value_undefined(&result);
    return result;
}
}


/* [GC:] EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_dictionary_next(FVM_Object *dictionary, unsigned long *cursor, FVM_Value *key, FVM_Value *pair)
{
    if (*cursor >= dictionary->indexed.size())
    {
        return 0;
    }
    fvm_movieclip_storage::Slots::const_iterator entry = dictionary->indexed.begin();
    for (unsigned long ordinal = 0; ordinal < *cursor; ++ordinal)
    {
        ++entry;
    }
    ++*cursor;
    if (entry->first < fvm_avm2::FirstEntry)
    {
        return -1;
    }
    *pair = entry->second;
    if (pair->type != FVM_VALUE_OBJECT || !pair->object || !fvm_avm2::key_of(*pair->object, *key))
    {
        return -1;
    }
    return 1;
}


/* [GC:] EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_dictionary_pair(FVM_Object *entry, FVM_Value *key, FVM_Value *value)
{
    if (!fvm_avm2::key_of(*entry, *key))
    {
        return 0;
    }
    *value = fvm_avm2::load_slot(entry, 1);
    return 1;
}

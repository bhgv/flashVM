/* Copyright (c) 2026 bhgv
 * [GC:] EN: Map typed keys to rooted values with optional weak object identities.
 * RU: Сопоставлять типизированные ключи с удерживаемыми значениями и слабыми ссылками на объекты.
 */
#include "library_dictionary.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/debug_snapshot.h"
#include "dictionary_index.hpp"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long FirstEntry = LibrarySecond; /* Indices before this hold the class tag and weak flag. */


/* EN: Borrow pair matching key by hash in index, returning zero if no live pair exists.
 * RU: Заимствовать пару по ключу и хешу из индекса либо вернуть ноль для отсутствующего ключа. */
unsigned long find(FVM_Object &dictionary, const FVM_Value &key, DictionaryIndex *index, uint32_t hash,
                   FVM_Object *&pair)
{
    if (index)
    {
        return index->find(dictionary, key, hash, pair);
    }
    /* EN: Managed pairs remain readable even when the optional index could not be allocated.
     * RU: Если памяти для индекса нет, управляемые пары по-прежнему доступны. */
    for (Slots::const_iterator it = dictionary.indexed.begin(); it != dictionary.indexed.end(); ++it)
    {
        if (it->first >= FirstEntry)
        {
            FVM_Value stored;
            if (it->second.type == FVM_VALUE_OBJECT && it->second.object &&
                dictionary_key(*it->second.object, stored) && dictionary_equal(key, stored))
            {
                pair = it->second.object;
                return it->first;
            }
        }
    }
    return 0;
}


/* [GC:] EN: Install a pair in free_slot using the caller's validated key and
 * managed value retained. Attach hash to index only after publishing the pair.
 * RU: Записать в free_slot проверенный key и управляемое значение retained.
 * Передать hash в index только после публикации пары. */
FVM_Result publish(FVM_Object &dictionary, unsigned long free_slot, const FVM_Value &key,
                   const FVM_Value &retained, DictionaryIndex *index, uint32_t hash)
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
        DictionaryWeakKey *weak = new (std::nothrow) DictionaryWeakKey(*key.object, *entry);
        if (!weak)
        {
            return FVM_OUT_OF_MEMORY;
        }
        entry->resource = weak;
        entry->release_resource = release_dictionary_key;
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
    if (index)
    {
        index->insert(static_cast<unsigned int>(free_slot), hash, *entry);
    }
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
    DictionaryIndex *index = DictionaryIndex::get(dictionary, dictionary.indexed.size() > FirstEntry);
    FVM_Object *pair = 0;
    const unsigned long slot = find(dictionary, key, index, dictionary_hash(key), pair);
    present = slot != 0;
    if (present)
    {
        out = load_slot(pair, 1);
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
    DictionaryIndex *index = DictionaryIndex::get(dictionary, true);
    const uint32_t hash = dictionary_hash(key);
    FVM_Object *pair = 0;
    const unsigned long existing = find(dictionary, key, index, hash, pair);
    if (existing)
    {
        pair->indexed[1] = retained;
        return FVM_OK;
    }
    if (index)
    {
        const unsigned int slot = index->prepare();
        return slot ? publish(dictionary, slot, key, retained, index, hash) : FVM_UNSUPPORTED;
    }
    unsigned long free_slot = 0;
    for (unsigned long i = FirstEntry; i < FirstEntry + FVM_AVM2_DICTIONARY_ENTRY_LIMIT && !free_slot; ++i)
    {
        FVM_Object *entry = load_object(&dictionary, i);
        FVM_Value ignored;
        if (!entry || !dictionary_key(*entry, ignored))
        {
            free_slot = i;
        }
    }
    if (!free_slot)
    {
        return FVM_UNSUPPORTED;
    }
    return publish(dictionary, free_slot, key, retained, 0, hash);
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
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Decode dense AMF pairs without building a redundant index. If a guest
     * callback has already requested one, keep it current through the append.
     * RU: Читать плотные пары AMF без лишнего индекса. Если его уже запросил
     * гостевой обработчик, обновлять его при каждом добавлении. */
    DictionaryIndex *index = DictionaryIndex::get(dictionary, false);
    if (index && !index->prepare_append(slot))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return publish(dictionary, slot, key, retained, index, index ? dictionary_hash(key) : 0);
}


/* [GC:] EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
bool dictionary_pair(const FVM_Value &entry, FVM_Value &key, FVM_Value &value)
{
    if (entry.type != FVM_VALUE_OBJECT || !entry.object || !dictionary_key(*entry.object, key))
    {
        return false;
    }
    value = load_slot(entry.object, 1);
    return true;
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
void dictionary_erase(FVM_Object &dictionary, const FVM_Value &key)
{
    DictionaryIndex *index = DictionaryIndex::get(dictionary, dictionary.indexed.size() > FirstEntry);
    FVM_Object *pair = 0;
    const unsigned long slot = find(dictionary, key, index, dictionary_hash(key), pair);
    if (slot)
    {
        if (index)
        {
            index->erase(static_cast<unsigned int>(slot));
        }
        dictionary.indexed.erase(slot);
    }
}


/* EN/RU: See library_dictionary.hpp. / См. library_dictionary.hpp. */
size_t dictionary_next(FVM_Object &dictionary, size_t cursor)
{
    if (dictionary.indexed.size() <= FirstEntry)
    {
        return 0;
    }
    const DictionaryIndex *index = DictionaryIndex::get(dictionary, true);
    const size_t end = index ? index->end() : FirstEntry + FVM_AVM2_DICTIONARY_ENTRY_LIMIT;
    for (size_t i = cursor < FirstEntry ? FirstEntry : cursor + 1; i < end; ++i)
    {
        FVM_Object *entry = load_object(&dictionary, static_cast<unsigned long>(i));
        FVM_Value key;
        if (entry && dictionary_key(*entry, key))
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
    if (entry && dictionary_key(*entry, result))
    {
        return value ? load_slot(entry, 1) : result;
    }
    fvm_value_undefined(&result);
    return result;
}
}


/* [GC:] EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_dictionary_next(FVM_Object *dictionary, unsigned long *cursor, const void **next,
                              FVM_Value *key, FVM_Value *pair)
{
    if (*cursor >= dictionary->indexed.size())
    {
        return 0;
    }
    typedef fvm_movieclip_storage::Slots::entry Entry;
    const Entry *entry = static_cast<const Entry *>(*next);
    if (!entry)
    {
        entry = &*dictionary->indexed.begin();
        for (unsigned long ordinal = 0; ordinal < *cursor; ++ordinal)
        {
            entry = entry->next;
        }
    }
    *next = entry->next;
    ++*cursor;
    if (entry->first < fvm_avm2::FirstEntry)
    {
        return -1;
    }
    *pair = entry->second;
    if (pair->type != FVM_VALUE_OBJECT || !pair->object || !fvm_avm2::dictionary_key(*pair->object, *key))
    {
        return -1;
    }
    return 1;
}


/* [GC:] EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_dictionary_pair(FVM_Object *entry, FVM_Value *key, FVM_Value *value)
{
    if (!fvm_avm2::dictionary_key(*entry, *key))
    {
        return 0;
    }
    *value = fvm_avm2::load_slot(entry, 1);
    return 1;
}

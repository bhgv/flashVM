/* Copyright (c) 2026 bhgv
 * [GC:] EN: Typed exact-key chains and reusable private slots for an owner-local Dictionary.
 * RU: Цепочки точных ключей и повторное использование закрытых ячеек Dictionary владельца.
 */
#include "dictionary_index.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include <algorithm>
#include <functional>
#include <memory>

namespace fvm_avm2
{
namespace
{
const unsigned int First = LibrarySecond; /* Slots below First contain the class and weak flag. */
const unsigned int Unused = LibraryFirst; /* Distinct from a chain end and every valid pair slot. */


/* [GC:] EN: Release the index owned by the Dictionary resource.
 * RU: Освободить индекс, принадлежащий ресурсу Dictionary. */
void release_index(void *data)
{
    delete static_cast<DictionaryIndex *>(data);
}


/* [GC:] EN: A surviving pair can lose its weak key after deletion and slot reuse.
 * Only notify an index while this particular pair is still attached.
 * RU: Старая пара может потерять слабый ключ после повторного использования ячейки.
 * Уведомлять индекс лишь пока к нему подключена именно эта пара. */
void expired(FVM_Object &pair)
{
    DictionaryWeakKey *key = static_cast<DictionaryWeakKey *>(pair.resource);
    if (key->index)
    {
        key->index->erase(key->slot);
    }
}
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
DictionaryWeakKey::DictionaryWeakKey(FVM_Object &object, FVM_Object &pair)
    : target(object, &pair, 1, expired), index(0), slot(0)
{
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void release_dictionary_key(void *handle)
{
    DictionaryWeakKey *key = static_cast<DictionaryWeakKey *>(handle);
    if (key->index)
    {
        key->index->erase(key->slot);
    }
    delete key;
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
bool dictionary_key(FVM_Object &pair, FVM_Value &key)
{
    if (pair.release_resource == release_dictionary_key)
    {
        FVM_Object *target = static_cast<DictionaryWeakKey *>(pair.resource)->target.get();
        key = fvm_movieclip_storage::object(target);
        return target != 0;
    }
    key = load_slot(&pair, 0);
    return true;
}


namespace
{


/* EN: Fold a typed payload into the bucket bits for both generic and native reads.
 * RU: Свести типизированные данные к битам корзины для обычных и машинных чтений. */
uint32_t mix(uint32_t hash, uint64_t bits)
{
    hash ^= static_cast<uint32_t>(bits) ^ static_cast<uint32_t>(bits >> 32);
    hash ^= hash >> 16;
    hash *= FVM_DICTIONARY_HASH_MIX;
    return hash ^ (hash >> 16);
}


/* EN: Coalesce both zero signs and all NaN payloads before hashing a Number.
 * RU: Объединить знаки нуля и представления NaN до хеширования Number. */
uint32_t number_hash(double number)
{
    uint64_t bits = 0;
    if (number != number)
    {
        bits = 1;
    }
    else if (number != 0)
    {
        std::memcpy(&bits, &number, sizeof(bits));
    }
    return mix(FVM_DICTIONARY_HASH_START ^ FVM_VALUE_NUMBER, bits);
}


/* EN: Compare an unboxed Number to the exact stored key.
 * RU: Сравнить распакованное число с точным сохранённым ключом. */
bool matches(double number, const FVM_Value &stored)
{
    return stored.type == FVM_VALUE_NUMBER &&
        (number == stored.number || (number != number && stored.number != stored.number));
}


/* EN: Use ordinary typed equality for a boxed key.
 * RU: Применить обычное типизированное сравнение для упакованного ключа. */
bool matches(const FVM_Value &key, const FVM_Value &stored)
{
    return dictionary_equal(key, stored);
}
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
uint32_t dictionary_hash(const FVM_Value &key)
{
    uint64_t bits = 0;
    uint32_t hash = FVM_DICTIONARY_HASH_START ^ static_cast<uint32_t>(key.type);
    switch (key.type)
    {
    case FVM_VALUE_OBJECT:
        bits = reinterpret_cast<uintptr_t>(key.object);
        break;
    case FVM_VALUE_NUMBER:
        return number_hash(key.number);
    case FVM_VALUE_BOOLEAN:
        bits = key.boolean;
        break;
    case FVM_VALUE_STRING:
    {
        const size_t size = fvm_value_string_size(&key);
        for (size_t i = 0; i < size; ++i)
        {
            hash = (hash ^ static_cast<unsigned char>(key.string[i])) * FVM_DICTIONARY_HASH_FACTOR;
        }
        break;
    }
    default:
        break;
    }
    return mix(hash, bits);
}


/* EN: Compare typed keys by value for scalars or by identity for objects.
 * RU: Сравнить скалярные ключи по значению, а объектные по идентичности. */
bool dictionary_equal(const FVM_Value &a, const FVM_Value &b)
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
        return matches(a.number, b);
    case FVM_VALUE_STRING:
    {
        const size_t size = fvm_value_string_size(&a);
        return size == fvm_value_string_size(&b) && (!size || !std::memcmp(a.string, b.string, size));
    }
    default:
        return true;
    }
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
DictionaryIndex::~DictionaryIndex()
{
    for (size_t i = 0; i < links_.size(); ++i)
    {
        if (links_[i].weak)
        {
            links_[i].weak->index = 0;
        }
    }
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
unsigned int DictionaryIndex::end() const
{
    return First + static_cast<unsigned int>(links_.size());
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void DictionaryIndex::grow(unsigned int slot)
{
    const size_t count = slot - First + 1;
    if (count <= buckets_.size())
    {
        return;
    }
    size_t size = FVM_DICTIONARY_INITIAL_BUCKETS;
    while (size < count)
    {
        size *= 2;
    }
    links_.reserve(size);
    holes_.reserve(size);
    fvm_detail::vector<unsigned int> heads(size);
    for (unsigned int i = First; i < end(); ++i)
    {
        Link &item = links_[i - First];
        if (item.next != Unused)
        {
            unsigned int &head = heads[item.hash & (size - 1)];
            item.next = head;
            head = i;
        }
    }
    buckets_.swap(heads);
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void DictionaryIndex::link(unsigned int slot, uint32_t hash, FVM_Object &pair)
{
    Link &item = links_[slot - First];
    unsigned int &head = buckets_[hash & (buckets_.size() - 1)];
    item.hash = hash;
    item.next = head;
    head = slot;
    if (pair.release_resource == release_dictionary_key)
    {
        item.weak = static_cast<DictionaryWeakKey *>(pair.resource);
        item.weak->slot = slot;
        item.weak->index = this;
    }
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void DictionaryIndex::recycle(unsigned int slot)
{
    links_[slot - First].next = Unused;
    holes_.push_back(slot);
    std::push_heap(holes_.begin(), holes_.end(), std::greater<unsigned int>());
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
DictionaryIndex *DictionaryIndex::get(FVM_Object &owner, bool create)
{
    if (owner.release_resource == release_index)
    {
        return static_cast<DictionaryIndex *>(owner.resource);
    }
    if (!create || owner.resource || owner.release_resource)
    {
        return 0;
    }
    try
    {
        std::auto_ptr<DictionaryIndex> index(new DictionaryIndex);
        typedef fvm_movieclip_storage::Slots Slots;
        unsigned int end = First;
        for (Slots::const_iterator it = owner.indexed.begin(); it != owner.indexed.end(); ++it)
        {
            if (it->first >= First + FVM_AVM2_DICTIONARY_ENTRY_LIMIT)
            {
                return 0;
            }
            if (it->first >= end)
            {
                end = static_cast<unsigned int>(it->first + 1);
            }
        }
        if (end > First)
        {
            index->grow(end - 1);
            index->links_.resize(end - First);
            for (unsigned int slot = First; slot < end; ++slot)
            {
                FVM_Object *pair = load_object(&owner, slot);
                FVM_Value key;
                if (pair && dictionary_key(*pair, key))
                {
                    index->link(slot, dictionary_hash(key), *pair);
                }
                else
                {
                    index->recycle(slot);
                }
            }
        }
        owner.release_resource = release_index;
        owner.resource = index.get();
        return index.release();
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
template <class Key>
unsigned int DictionaryIndex::lookup(FVM_Object &owner, const Key &key, uint32_t hash, FVM_Object *&pair) const
{
    if (links_.empty())
    {
        return 0;
    }
    unsigned int slot = buckets_[hash & (buckets_.size() - 1)];
    while (slot)
    {
        const Link &item = links_[slot - First];
        if (item.hash == hash)
        {
            FVM_Value stored;
            pair = load_object(&owner, slot);
            if (pair && dictionary_key(*pair, stored) && matches(key, stored))
            {
                return slot;
            }
        }
        slot = item.next;
    }
    return 0;
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
unsigned int DictionaryIndex::find(FVM_Object &owner, const FVM_Value &key, uint32_t hash, FVM_Object *&pair) const
{
    return lookup(owner, key, hash, pair);
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
const double *DictionaryIndex::number(FVM_Object *owner, double key)
{
    const DictionaryIndex *index = get(*owner, false);
    FVM_Object *pair = 0;
    if (!index || !index->lookup(*owner, key, number_hash(key), pair))
    {
        return 0;
    }
    const fvm_movieclip_storage::Slots::const_iterator value = pair->indexed.find(1);
    if (value == pair->indexed.end() || value->second.type != FVM_VALUE_NUMBER || value->second.metatable)
    {
        return 0;
    }
    return &value->second.number;
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
unsigned int DictionaryIndex::prepare()
{
    if (!holes_.empty())
    {
        return holes_.front();
    }
    if (links_.size() == FVM_AVM2_DICTIONARY_ENTRY_LIMIT)
    {
        return 0;
    }
    grow(end());
    return end();
}


/* EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
bool DictionaryIndex::prepare_append(unsigned long slot)
{
    if (slot != end())
    {
        return false;
    }
    grow(end());
    return true;
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void DictionaryIndex::insert(unsigned int slot, uint32_t hash, FVM_Object &pair)
{
    if (slot == end())
    {
        links_.push_back(Link());
    }
    else
    {
        std::pop_heap(holes_.begin(), holes_.end(), std::greater<unsigned int>());
        holes_.pop_back();
    }
    link(slot, hash, pair);
}


/* [GC:] EN/RU: See dictionary_index.hpp. / См. dictionary_index.hpp. */
void DictionaryIndex::erase(unsigned int slot)
{
    Link &item = links_[slot - First];
    unsigned int *cursor = &buckets_[item.hash & (buckets_.size() - 1)];
    while (*cursor != slot)
    {
        cursor = &links_[*cursor - First].next;
    }
    *cursor = item.next;
    if (item.weak)
    {
        item.weak->index = 0;
        item.weak = 0;
    }
    recycle(slot);
}
}

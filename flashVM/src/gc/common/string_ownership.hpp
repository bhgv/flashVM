/* Copyright (c) 2027 bhgv
 * [GC:] EN: Stable exact-start hash entries with an intrusive address-ordered
 * range index. No second allocation is required for interior-string ownership.
 * RU: Стабильные записи хеша начал буферов и встроенный индекс диапазонов.
 * Для определения владельца среза второе выделение не требуется.
 */
#ifndef FVM_GC_STRING_OWNERSHIP_HPP
#define FVM_GC_STRING_OWNERSHIP_HPP /* Owner-local string range directory. */

#include "../../details/hash_table.hpp"


/* [GC:] EN: A hash value is also one node of the owner's AVL tree. Its address
 * and descriptor index remain stable during rotations and hash growth.
 * RU: Значение хеша одновременно служит узлом АВЛ-дерева владельца. Адрес
 * узла и индекс записи стабильны при вращениях и росте хеша. */
struct FVM_StringOwnershipRecord
{
    size_t index;                     /* Current packed descriptor position. */
    size_t start;                     /* Opaque allocation start address. */
    size_t length;                    /* Payload bytes; trailing NUL belongs to the allocation. */
    FVM_StringOwnershipRecord *left;  /* Earlier allocation starts. */
    FVM_StringOwnershipRecord *right; /* Later allocation starts. */
    int height;                       /* Height of the balanced subtree. */


    /* EN/RU: Empty unlinked hash value / Пустое несвязанное значение хеша. */
    FVM_StringOwnershipRecord() : index(0), start(0), length(0), left(0), right(0), height(1) {}
};

typedef fvm_detail::map<size_t, FVM_StringOwnershipRecord> FVM_StringOwnershipMap;
typedef FVM_StringOwnershipMap::entry FVM_StringIndexEntry;


/* [GC:] EN: Own indexing records, never the character buffers. Only the owner
 * mutates or queries the active tree. A worker can construct a separate tree
 * from copied allocation descriptors and swap it at certified acceptance.
 * RU: Владеть записями индекса, но не строковыми буферами. Действующее дерево
 * читает и меняет только владелец. Поток GC может построить отдельное дерево
 * из копии записей и обменять его при сертифицированной приёмке. */
class FVM_StringOwnership
{
    FVM_StringOwnershipMap entries_;   /* Exact-start lookup and node ownership. */
    FVM_StringOwnershipRecord *root_; /* Intrusive AVL root, owned by entries_. */

    FVM_StringOwnership(const FVM_StringOwnership &);            /* Never copy intrusive links. */
    FVM_StringOwnership &operator=(const FVM_StringOwnership &); /* Use swap at publication. */

public:
    typedef FVM_StringOwnershipMap::iterator iterator;
    typedef FVM_StringOwnershipMap::const_iterator const_iterator;


    /* EN/RU: Empty index / Пустой индекс. */
    FVM_StringOwnership() : root_(0) {}


    /* [GC:] EN: Register a distinct allocation start/length and descriptor index.
     * Return a stable index cell. On allocation failure or duplicate start,
     * throw without changing the existing owners. No buffer is accessed.
     * RU: Зарегистрировать отдельные start/length и index. Вернуть стабильную
     * ячейку индекса. При отказе памяти или повторе начала бросить исключение,
     * не меняя владельцев. Буферы не читаются. */
    size_t &insert(size_t start, size_t length, size_t index);


    /* [GC:] EN: Remove address from both indexes and transfer the entry to the
     * caller, or return null if absent. Does not allocate or free it.
     * RU: Снять address из обоих индексов и передать запись вызывающему,
     * либо вернуть ноль при отсутствии. Не выделяет и не освобождает память. */
    FVM_StringIndexEntry *extract(size_t address);


    /* [GC:] EN: Remove and delete an index entry, not its character buffer.
     * RU: Снять и удалить запись индекса, но не буфер строки. */
    void erase(size_t address) { delete extract(address); }


    /* [GC:] EN: Exchange two owned indexes in constant time.
     * RU: Обменять два индекса за постоянное время. */
    void swap(FVM_StringOwnership &other);


    /* [GC:] EN: Find the start of the buffer containing address, including
     * the final NUL; return null for a foreign address. No heap scan, no
     * dereference of bytes. Exact starts use the hash; interior uses AVL.
     * RU: Найти начало буфера, содержащего address, включая завершающий ноль;
     * для чужого адреса вернуть ноль. Без обхода кучи и чтения байтов. Начала
     * ищутся хешем, срезы — по АВЛ-дереву. */
    const char *owner(const char *address) const;


    /* EN/RU: Exact-start lookup / Поиск точного начала. */
    iterator find(size_t address) { return entries_.find(address); }
    const_iterator find(size_t address) const { return entries_.find(address); }
    iterator end() { return entries_.end(); }
    const_iterator end() const { return entries_.end(); }
    const FVM_StringIndexEntry *get_entry(size_t address) const { return entries_.get_entry(address); }
    size_t size() const { return entries_.size(); }
    bool empty() const { return entries_.empty(); }
};

#endif

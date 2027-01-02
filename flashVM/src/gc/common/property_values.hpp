/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish object property references through checked write operations.
 * RU: Публиковать ссылки свойств объекта через проверенные операции записи.
 */
#ifndef FVM_GC_PROPERTY_VALUES_HPP
#define FVM_GC_PROPERTY_VALUES_HPP

#include "reference_pages.hpp"
#include "../../details/hash_table.hpp"
#include <new>


/* [GC:] EN: Keep the stable hash-table entries and the old mutable accessors.
 * A caller receiving a mutable entry or map can write without a barrier. That
 * table then uses the live visitor for its remaining lifetime. Checked reads
 * do not expose mutable values. A retained version owns addresses only.
 * RU: Сохраняет стабильные адреса записей и прежние изменяемые интерфейсы.
 * После получения изменяемой ячейки или таблицы возможна запись без барьера,
 * поэтому дальше используется живой обход. Проверенное чтение не выдаёт
 * изменяемых значений. Удерживаемая версия хранит только адреса ссылок. */
template <class Key> class FVM_GCPropertyValues
{
public:
    typedef fvm_detail::map<Key, FVM_Value> Map; /* Authoritative table, shared with legacy callers. */
    typedef typename Map::iterator iterator;    /* Mutable iterator used by legacy internal callers. */
    typedef typename Map::const_iterator const_iterator; /* Existing iterator alias. */
    typedef typename Map::entry entry;          /* Stable layout of a table entry. */

private:
    Map values_;                             /* Accessed only by the VM owner. */
    FVM_GCReferencePages *references_;        /* Allocated on the first managed store. */
    FVM_Context *loss_context_; /* Borrowed owner, used only by checked writes. */
    unsigned long *losses_;                  /* Borrowed owner-local object-reference loss counter. */
    mutable bool exposed_;                   /* A raw mutable entry or table may have escaped. */


    /* [GC:] EN: Index entries relative to their owning table. Even and odd
     * keys distinguish addresses on its two sides, without deep radix paths
     * for the high bits common to nearby heap allocations.
     * RU: Индексировать записи относительно таблицы. Чётные и нечётные ключи
     * различают стороны адреса владельца и убирают общие старшие биты кучи. */
    size_t key_slot(const FVM_Value *value) const
    {
        const size_t address = reinterpret_cast<size_t>(value) / sizeof(void *);
        const size_t origin = reinterpret_cast<size_t>(this) / sizeof(void *);
        return address >= origin ? (address - origin) * 2 : (origin - address) * 2 - 1;
    }

    /* [GC:] EN: Count one possible loss, never a repeated store of the same handles.
     * RU: Считать возможную потерю, но не повторную запись тех же объектов. */
    void record_loss(const FVM_Value &before, const FVM_Value *after)
    {
        if (losses_)
        {
            fvm_gc_note_loss(*losses_, before, after, loss_context_);
        }
    }

public:

    /* [GC:] EN: Start with no references and no escaped mutable borrows.
     * RU: Начать без ссылок и без выданных изменяемых адресов. */
    FVM_GCPropertyValues() : references_(0), loss_context_(0), losses_(0), exposed_(false) {}


    /* [GC:] EN: Copy values without reusing the source's address-indexed projection.
     * RU: Скопировать значения без повторного использования индекса их адресов. */
    FVM_GCPropertyValues(const FVM_GCPropertyValues &source)
        : values_(source.values_), references_(0), loss_context_(0), losses_(0), exposed_(!source.empty()) {}


    /* [GC:] EN: Release the owner's projection; published views may still retain pages.
     * RU: Освободить отражение владельца. Опубликованные виды могут сохранять страницы. */
    ~FVM_GCPropertyValues() { delete references_; }


    /* [GC:] EN: Replace entries, retaining the original map's insertion-order contract.
     * RU: Заменить записи, сохранив прежний контракт порядка вставки. */
    FVM_GCPropertyValues &operator=(const Map &source)
    {
        exposed_ = true;
        values_ = source;
        return *this;
    }


    /* [GC:] EN: Replace entries with an independent copy of source.
     * RU: Заменить записи независимой копией source. */
    FVM_GCPropertyValues &operator=(const FVM_GCPropertyValues &source)
    {
        return *this = source.values_;
    }


    /* [GC:] EN: Borrow the authoritative table for a legacy caller.
     * RU: Заимствовать таблицу для прежнего интерфейса. */
    operator Map &() { exposed_ = true; return values_; }


    /* [GC:] EN: Legacy const iterators also permit mutable borrows.
     * RU: Прежние константные итераторы также выдают изменяемые ссылки. */
    operator const Map &() const { exposed_ = true; return values_; }


    /* [GC:] EN: Swap with a legacy map whose entries carry no published projection.
     * RU: Обменяться с таблицей, чьи записи не имеют опубликованного отражения. */
    void swap(Map &other)
    {
        exposed_ = true;
        values_.swap(other);
    }


    /* [GC:] EN: Borrow and exchange entries, keeping escaped table references valid.
     * RU: Заимствовать и обменять записи, сохранив действие выданных ссылок на таблицы. */
    void swap(FVM_GCPropertyValues &other) { swap(static_cast<Map &>(other)); }


    /* [GC:] EN: Clear entries and references. A raw table borrow cannot be revoked.
     * RU: Очистить записи и ссылки. Заимствование исходной таблицы отозвать нельзя. */
    void clear()
    {
        values_.clear();
        if (references_)
        {
            references_->clear();
        }
    }


    /* [GC:] EN: Erase key and clear its entry in future versions before recycling the address.
     * RU: Удалить key и очистить ссылку в будущих версиях до повторного использования адреса. */
    bool erase(const Key &key)
    {
        if ((references_ && !exposed_) || (losses_ && exposed_))
        {
            iterator found = values_.find(key);
            if (found != values_.end())
            {
                record_loss(found->second, 0);
                if (references_ && !exposed_ && fvm_gc_has_reference(found->second))
                {
                    const FVM_GCReferences empty = {0, 0, 0};
                    references_->store(key_slot(&found->second), empty);
                }
            }
        }
        return values_.erase(key);
    }


    /* EN/RU: Number of entries / число записей. */
    size_t size() const { return values_.size(); }


    /* EN/RU: Whether the table has entries / есть ли записи. */
    bool empty() const { return values_.empty(); }


    /* [GC:] EN: Expose the first mutable entry, if any.
     * RU: Выдать первую изменяемую запись при её наличии. */
    iterator begin() const
    {
        exposed_ = exposed_ || !empty();
        return values_.begin();
    }


    /* EN/RU: Past-the-end iterator / итератор за концом таблицы. */
    iterator end() const { return values_.end(); }


    /* [GC:] EN: Find a legacy mutable entry; future snapshots use the live values.
     * RU: Найти изменяемую запись. В будущих снимках используется живое хранилище. */
    iterator find(const Key &key) const
    {
        iterator found = values_.find(key);
        exposed_ = exposed_ || found != values_.end();
        return found;
    }


    /* [GC:] EN: Borrow a read-only value of key, or return null if absent.
     * RU: Заимствовать значение key только для чтения либо вернуть null при отсутствии. */
    const FVM_Value *get(const Key &key) const
    {
        const entry *found = get_entry(key);
        return found ? &found->second : 0;
    }


    /* [GC:] EN: Borrow the entry and its canonical key without mutable access.
     * RU: Заимствовать запись и её исходный ключ без выдачи изменяемого адреса. */
    const entry *get_entry(const Key &key) const { return values_.get_entry(key); }


    /* [GC:] EN: Borrow counted string-key data without allocating a name.
     * RU: Заимствовать значение строкового ключа с длиной без выделения имени. */
    const FVM_Value *get_bytes(const char *data, size_t size) const
    {
        const_iterator found = values_.find_bytes(data, size);
        return found == values_.end() ? 0 : &found->second;
    }


    /* EN: Read the Array insertion rank of key, or zero when absent.
     * RU: Прочитать номер вставки ключа массива или вернуть ноль при его отсутствии. */
    uint64_t insertion_order(const Key &key) const
    {
        const_iterator found = values_.find(key);
        return found != values_.end() ? found->insertion_order : 0;
    }


    /* EN: Restore key's existing Array insertion rank without changing its value.
     * RU: Восстановить номер вставки ключа массива без изменения значения. */
    void set_insertion_order(const Key &key, uint64_t rank)
    {
        iterator found = values_.find(key);
        if (found != values_.end())
        {
            found->insertion_order = rank;
        }
    }


    /* [GC:] EN: Attach only live owner stores to the context counter.
     * RU: Связать записи живого объекта со счётчиком контекста. */
    void track_losses(unsigned long *counter, FVM_Context *context = 0)
    {
        losses_ = counter;
        loss_context_ = context;
    }


    /* EN: Share insertion ordering with the owning Array's other map.
     * RU: Использовать общий порядок вставки с другой таблицей массива-владельца. */
    void track_insertions(uint64_t *counter) { values_.track_insertions(counter); }


    /* [GC:] EN: Materialize or borrow an escaped mutable value from a legacy operation.
     * RU: Создать либо выдать изменяемое значение прежнему интерфейсу. */
    FVM_Value &operator[](const Key &key)
    {
        exposed_ = true;
        return values_[key];
    }


    /* [GC:] EN: Store through a barrier while keeping the original cell address.
     * Allocation failure in the optional mirror leaves valid live storage.
     * RU: Записать через барьер в ячейку с прежним адресом. Отказ выделения
     * вспомогательного отражения не нарушает живое хранилище. */
    void set(const Key &key, const FVM_Value &value)
    {
        FVM_Value &slot = values_[key];
        record_loss(slot, &value);
        if (!exposed_ && !references_ && fvm_gc_has_reference(value))
        {
            references_ = new (std::nothrow) FVM_GCReferencePages;
            exposed_ = !references_;
        }
        if (!exposed_ && references_)
        {
            fvm_gc_store_ref(*references_, key_slot(&slot), slot, value);
        }
        else
        {
            slot = value;
        }
    }


    /* [GC:] EN: Check whether all references are described without reading the table.
     * RU: Проверить полноту отражения, не читая таблицу. */
    bool versioned() const { return !exposed_ && (!references_ || references_->valid()); }


    /* [GC:] EN: Borrow the projection of a checked table; null means there are no references.
     * RU: Заимствовать отражение проверенной таблицы. Null означает отсутствие ссылок. */
    const FVM_GCReferencePages *references() const { return references_; }


    /* [GC:] EN: Borrow entries for the owner's nonmutating visitor.
     * RU: Заимствовать записи для обхода владельцем без изменений. */
    const entry *read_entries() const { return values_.read_entries(); }
};

#endif

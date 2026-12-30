/* FlashVM: C++98 containers and implementation utilities: hash table.
 * File: src/details/hash_table.hpp.
 */

#ifndef FVM_DETAILS_HASH_TABLE_HPP
/* Define FVM DETAILS HASH TABLE HPP constant or compilation switch. */
#define FVM_DETAILS_HASH_TABLE_HPP
#include "string.hpp"
#include <cstddef>
#include <new>
#include <stdint.h>

namespace fvm_detail
{


/* Compute and return hash key. */
inline unsigned long hash_bytes(const char *data, size_t size)
{
    unsigned long h = 2166136261UL;
    for (size_t i = 0; i < size; ++i)
    {
        h = (h ^ (unsigned char)data[i]) * 16777619UL;
    }
    return h;
}


/* EN: Hash the owned string exactly as its counted borrowed key.
 * RU: Хешировать строку так же, как её заимствованный ключ с длиной. */
inline unsigned long hash_key(const fvm_detail::string &s)
{
    return hash_bytes(s.data(), s.size());
}


/* Compute and return hash key. */
inline unsigned long hash_key(unsigned long k)
{

    /* Computation / Вычисление и обновление состояния. */
    k ^= k >> 16;
    k *= 2654435761UL;
    return k;
}

/* Stable linked entries preserve deterministic enumeration order. A bucket array


   provides average O(1) lookup; resizing never invalidates entry addresses. */
/* Define map class and its representation. */
template <class K, class V> class map
{
  public:


    /* Define entry struct and its representation. */
    struct entry
    {
        const K first;      /* Key associated with this map entry. */
        V second;           /* Value associated with this map entry. */
        entry *next;        /* Link to the next entry. */
        entry *previous;    /* Prior entry in enumeration order, or null at the head. */
        entry *bucket_next; /* Next entry in the same hash bucket. */
        uint64_t insertion_order; /* EN: Shared insertion position, or zero. RU: Общий порядковый номер или ноль. */


        /* EN: Construct an unlinked entry with a copy of key k.
         * RU: Создать несвязанную запись с копией ключа k. */
        entry(const K &k) : first(k), second(), next(0), previous(0), bucket_next(0), insertion_order(0)
        {
        }
    };


    /* Define iterator class and its representation. */
    class iterator
    {
        entry *p_; /* Entry referenced by this iterator. */

      public:


        /* Initialize iterator and its owned state. */
        iterator(entry *p = 0) : p_(p)
        {
        }

        /* Compute and return &operator*() const. */
        entry &operator*() const
        {
            return *p_;
        }

        /* Apply operator-> to the supplied operands. */
        entry *operator->() const
        {
            return p_;
        }


        /* Compute and return &operator++(). */
        iterator &operator++()
        {
            if (p_)
            {
                p_ = p_->next;
            }
            return *this;
        }

        /* Compare both operands for equality. */
        bool operator==(const iterator &o) const
        {
            return p_ == o.p_;
        }

        /* Compare both operands for inequality. */
        bool operator!=(const iterator &o) const
        {
            return p_ != o.p_;
        }
    };

    typedef iterator const_iterator;

  private:

    entry **buckets_;                                        /* Hash bucket storage owned by the table. */
    size_t capacity_ /* Allocated storage limit; zero may denote an unbounded queue. */,
        count_;                                              /* Number of active entries. */
    entry *head_ /* First entry in the sequence. */, *tail_; /* Last entry in the sequence. */
    uint64_t *insertion_counter_; /* EN: Optional owner counter. RU: Необязательный счётчик владельца. */


    /* EN: Preserve old ranks on a staged replacement. New slots follow existing ones.
     * RU: Сохранить номера при замене таблицы, добавляя новые записи после старых. */
    void rank_replacement(map &incoming, bool retain_existing)
    {
        for (entry *e = incoming.head_; e; e = e->next)
        {
            iterator previous = retain_existing ? find(e->first) : end();
            if (previous != end())
            {
                e->insertion_order = previous->insertion_order;
            }
            else
            {
                if (*insertion_counter_ != (uint64_t)-1)
                {
                    ++*insertion_counter_;
                }
                e->insertion_order = *insertion_counter_;
            }
        }
    }


    /* Rebuild hash buckets for the current value. */
    void rehash(size_t n)
    {
        entry **b = new entry *[n];
        for (size_t i = 0; i < n; ++i)
        {
            b[i] = 0;
        }
        for (entry *e = head_; e; e = e->next)
        {
            size_t k = hash_key(e->first) % n;
            e->bucket_next = b[k];
            b[k] = e;
        }
        delete[] buckets_;

        /* Computation / Вычисление и обновление состояния. */
        buckets_ = b;
        capacity_ = n;
    }

  public:


    /* Initialize map and its owned state. */
    map() : buckets_(0), capacity_(0), count_(0), head_(0), tail_(0), insertion_counter_(0)
    {
    }


    /* Initialize map and its owned state. */
    map(const map &m) : buckets_(0), capacity_(0), count_(0), head_(0), tail_(0), insertion_counter_(0)
    {
        try
        {
            for (entry *e = m.head_; e; e = e->next)
            {
                entry *copy = lookup_or_insert(e->first);
                copy->second = e->second;
                copy->insertion_order = e->insertion_order;
            }
        }
        catch (...)
        {
            clear();
            delete[] buckets_;
            throw;
        }
    }

    /* Compute and return &operator=(const map &m). */
    map &operator=(const map &m)
    {
        if (this != &m)
        {


            map tmp(m);
            swap(tmp);
        }
        return *this;
    }


    /* Release the resources owned by this map instance. */
    ~map()
    {
        clear();
        delete[] buckets_;
    }


    /* EN: Exchange stored entries. Each owner keeps its own insertion counter.
     * RU: Обменяться записями. Каждый владелец сохраняет свой счётчик вставок. */
    void swap(map &m)
    {
        if (insertion_counter_ != m.insertion_counter_)
        {
            if (insertion_counter_)
            {
                rank_replacement(m, !m.insertion_counter_);
            }
            if (m.insertion_counter_)
            {
                m.rank_replacement(*this, !insertion_counter_);
            }
        }
        entry **b = buckets_;

        /* Computation / Вычисление и обновление состояния. */
        buckets_ = m.buckets_;
        m.buckets_ = b;
        size_t n = capacity_;

        /* Computation / Вычисление и обновление состояния. */
        capacity_ = m.capacity_;
        m.capacity_ = n;
        n = count_;
        count_ = m.count_;
        m.count_ = n;
        entry *p = head_;

        /* Computation / Вычисление и обновление состояния. */
        head_ = m.head_;
        m.head_ = p;
        p = tail_;
        tail_ = m.tail_;
        m.tail_ = p;
    }


    /* Clear the current value. */
    void clear()
    {
        entry *e = head_;
        while (e)
        {
            entry *n = e->next;
            delete e;
            e = n;
        }

        /* Computation / Вычисление и обновление состояния. */
        head_ = tail_ = 0;
        count_ = 0;
        for (size_t i = 0; i < capacity_; ++i)
        {
            buckets_[i] = 0;
        }
    }


    /* EN: Unlink key from its bucket and enumeration. Return its ownership
     * to the caller, or null for an absent key. Other entries stay valid.
     * RU: Исключить key из корзины и порядка обхода. Передать владение
     * вызывающему или вернуть ноль при отсутствии ключа. */
    entry *extract(const K &key)
    {
        if (!capacity_)
        {
            return 0;
        }

        /* Initialization / Инициализация локального состояния. */
        size_t bucket = hash_key(key) % capacity_;
        entry **link = &buckets_[bucket];
        while (*link && !((*link)->first == key))
        {
            link = &(*link)->bucket_next;
        }
        if (!*link)
        {
            return 0;
        }
        entry *victim = *link;
        *link = victim->bucket_next;
        if (victim->previous)
        {
            victim->previous->next = victim->next;
        }
        else
        {
            head_ = victim->next;
        }
        if (victim->next)
        {
            victim->next->previous = victim->previous;
        }
        else
        {
            tail_ = victim->previous;
        }
        --count_;
        victim->next = victim->previous = victim->bucket_next = 0;
        return victim;
    }


    /* EN: Unlink and destroy key. Return true when the entry existed.
     * RU: Исключить и уничтожить key. Вернуть true при наличии записи. */
    bool erase(const K &key)
    {
        entry *victim = extract(key);
        const bool present = victim != 0;
        delete victim;
        return present;
    }


    /* Return the number of stored elements. */
    size_t size() const
    {
        return count_;
    }


    /* Report whether the container has no elements. */
    bool empty() const
    {
        return count_ == 0;
    }


    /* Return an iterator to the first element. */
    iterator begin() const
    {
        return iterator(head_);
    }


    /* EN: Borrow the first entry for a read-only traversal.
     * RU: Заимствовать первую запись для обхода только на чтение. */
    const entry *read_entries() const { return head_; }


    /* Return the iterator past the last element. */
    iterator end() const
    {
        return iterator(0);
    }


    /* Find the current value. */
    iterator find(const K &key) const
    {
        if (!capacity_)
        {
            return end();
        }
        for (entry *e = buckets_[hash_key(key) % capacity_]; e; e = e->bucket_next)
        {
            if (e->first == key)
            {
                return iterator(e);
            }
        }
        return end();
    }


    /* EN: Borrow an entry without mutable access, or return null if key is absent.
     * RU: Заимствовать запись только для чтения либо вернуть null при отсутствии ключа. */
    const entry *get_entry(const K &key) const { return find(key).operator->(); }


    /* EN: For string keys, find counted bytes without allocating a temporary key.
     * RU: Для строковых ключей найти байты с длиной без выделения временного ключа. */
    iterator find_bytes(const char *data, size_t size) const
    {
        if (!capacity_)
        {
            return end();
        }
        for (entry *e = buckets_[hash_bytes(data, size) % capacity_]; e; e = e->bucket_next)
        {
            if (e->first.size() == size && std::memcmp(e->first.data(), data, size) == 0)
            {
                return iterator(e);
            }
        }
        return end();
    }


    /* EN: Use the owner's counter for future insertions. The owner outlives the table.
     * RU: Использовать счётчик владельца для новых записей. Владелец живёт дольше таблицы. */
    void track_insertions(uint64_t *counter)
    {
        insertion_counter_ = counter;
    }

  private:


    /* EN: Return the entry at key, appending a default slot if absent.
     * Allocation may fail before insertion. Existing entries stay valid.
     * RU: Вернуть ячейку key, при отсутствии добавить ячейку со значением
     * по умолчанию. Выделение может отказать до вставки. Старые ячейки живы. */
    entry *lookup_or_insert(const K &key)
    {
        iterator it = find(key);
        if (it != end())
        {
            return it.operator->();
        }
        if (insertion_counter_ && *insertion_counter_ == (uint64_t)-1)
        {
            throw std::bad_alloc();
        }
        if (!capacity_ || (count_ + 1) * 4 >= capacity_ * 3)
        {
            rehash(capacity_ ? capacity_ * 2 : 16);
        }

        /* Initialization / Инициализация локального состояния. */
        entry *e = new entry(key);
        size_t k = hash_key(key) % capacity_;

        /* Computation / Вычисление и обновление состояния. */
        e->bucket_next = buckets_[k];
        buckets_[k] = e;
        e->previous = tail_;
        if (tail_)
        {
            tail_->next = e;
        }
        else
        {
            head_ = e;
        }

        /* Computation / Вычисление и обновление состояния. */
        tail_ = e;
        ++count_;
        if (insertion_counter_)
        {
            e->insertion_order = ++*insertion_counter_;
        }
        return e;
    }

  public:


    /* EN: Return the value at key, inserting a default on a successful new allocation.
     * RU: Вернуть значение key, добавив пустую запись при успешном выделении. */
    V &operator[](const K &key)
    {
        return lookup_or_insert(key)->second;
    }
};
} // namespace fvm_detail
#endif

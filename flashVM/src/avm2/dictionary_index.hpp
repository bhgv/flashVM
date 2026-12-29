/* Copyright (c) 2026 bhgv
 * [GC:] EN: Index Dictionary slots without storing additional managed key or value references.
 * RU: Индексировать ячейки Dictionary без дополнительных управляемых ссылок на ключи и значения.
 */
#ifndef FVM_AVM2_DICTIONARY_INDEX_HPP
#define FVM_AVM2_DICTIONARY_INDEX_HPP
#include "library_dictionary.hpp"
#include "../gc/common/weak_object.hpp"
#include "../details/vector.hpp"
#include <stdint.h>

namespace fvm_avm2
{
class DictionaryIndex;


/* [GC:] EN: A private pair owns its weak key and can outlive its Dictionary.
 * RU: Закрытая пара владеет слабым ключом и может пережить свой Dictionary. */
struct DictionaryWeakKey
{
    FVM_WeakObjectRef target; /* Clears the dependent value at expiry. */
    DictionaryIndex *index;   /* Cleared before the index or the slot is reused. */
    unsigned int slot;        /* Valid only while attached to index. */


    /* [GC:] EN: Observe object and notify the index when pair loses its dependent value.
     * RU: Наблюдать object и уведомлять индекс об утрате зависимого значения pair. */
    DictionaryWeakKey(FVM_Object &object, FVM_Object &pair);
};


/* [GC:] EN: Release the private pair's handle and detach any index observer.
 * RU: Освободить ссылку закрытой пары и отсоединить наблюдателя индекса. */
void release_dictionary_key(void *handle);


/* [GC:] EN: Read the key from a rooted pair, returning false for retired keys.
 * RU: Прочитать ключ удерживаемой пары, возвращая false для удалённого ключа. */
bool dictionary_key(FVM_Object &pair, FVM_Value &key);


/* EN: Hash the same type and payload that dictionary_equal compares.
 * RU: Хешировать тип и значение, сравниваемые dictionary_equal. */
uint32_t dictionary_hash(const FVM_Value &key);


/* EN: Compare typed keys, including all NaNs and both signs of zero.
 * RU: Сравнить типизированные ключи, в том числе все NaN и оба знака нуля. */
bool dictionary_equal(const FVM_Value &a, const FVM_Value &b);


/* [GC:] EN: Owner-local chains use private slot numbers. A minimum heap supplies
 * deleted and expired slots in the same order as the original enumeration.
 * RU: Цепочки владельца используют номера закрытых ячеек. Минимальная куча
 * выдаёт удалённые и истёкшие ячейки в прежнем порядке перечисления. */
class DictionaryIndex
{
    struct Link
    {
        uint32_t hash;            /* Filter collisions before opening a managed pair. */
        unsigned int next;        /* Bucket successor, zero at the end, one for an unused slot. */
        DictionaryWeakKey *weak;  /* Optional native observer, unlinked in either destruction order. */
    };

    fvm_detail::vector<Link> links_;            /* Dense span starting at the first private pair. */
    fvm_detail::vector<unsigned int> buckets_;  /* Heads of chains, zero for an empty bucket. */
    fvm_detail::vector<unsigned int> holes_;    /* Preallocated space for allocation-free retirement. */


    /* EN: Make slot available for assignment without later allocation.
     * RU: Подготовить slot к записи без последующих выделений памяти. */
    void grow(unsigned int slot);


    /* [GC:] EN: Link one prepared slot after pair is owned by the Dictionary.
     * RU: Связать подготовленный slot после передачи pair словарю. */
    void link(unsigned int slot, uint32_t hash, FVM_Object &pair);


    /* EN: Mark an unused slot reusable, preserving the smallest slot at the front.
     * RU: Освободить slot для повторного использования с минимальным номером во главе. */
    void recycle(unsigned int slot);


    /* [GC:] EN: Share the collision walk for a Number or a boxed key. Borrow pair on a hit, return zero on a miss.
     * RU: Общий обход коллизий для Number и упакованного ключа. При успехе заимствовать pair, при промахе вернуть ноль. */
    template <class Key>
    unsigned int lookup(FVM_Object &owner, const Key &key, uint32_t hash, FVM_Object *&pair) const;

  public:


    /* [GC:] EN: Borrow the Number at key from a guarded, rooted owner until the
     * next mutation or safe point. A miss or other type returns null without allocation.
     * RU: Заимствовать Number по key из проверенного owner до изменения или точки
     * сборки. При промахе либо другом типе вернуть ноль без выделений памяти. */
    static const double *number(FVM_Object *owner, double key);



    /* [GC:] EN: Disconnect remaining native observers before releasing storage.
     * RU: Отсоединить оставшихся наблюдателей перед освобождением памяти. */
    ~DictionaryIndex();


    /* [GC:] EN: Borrow the existing index of owner, building one if create is set.
     * On allocation failure return null and preserve the managed slot table.
     * RU: Заимствовать индекс owner, при create построить отсутствующий индекс.
     * При нехватке памяти вернуть ноль, сохранив управляемую таблицу. */
    static DictionaryIndex *get(FVM_Object &owner, bool create);


    /* EN: Return the first slot beyond the indexed range.
     * RU: Вернуть первую ячейку за пределами индексированного диапазона. */
    unsigned int end() const;


    /* EN: Match key in owner by hash and equality, borrowing pair on a hit. Return zero for a miss.
     * RU: Найти key в owner по hash и точному равенству. При успехе заимствовать pair, при промахе вернуть ноль. */
    unsigned int find(FVM_Object &owner, const FVM_Value &key, uint32_t hash, FVM_Object *&pair) const;


    /* EN: Reserve space for the lowest available slot. Return zero at the pair limit.
     * RU: Зарезервировать место под младшую свободную ячейку. На пределе вернуть ноль. */
    unsigned int prepare();


    /* EN: Reserve space for AMF append at slot only if it follows the existing range.
     * RU: Подготовить slot для AMF, только если он следует сразу за текущим диапазоном. */
    bool prepare_append(unsigned long slot);


    /* [GC:] EN: Add a published pair in the slot returned by prepare without allocating.
     * RU: Добавить опубликованную pair в подготовленный slot без выделения памяти. */
    void insert(unsigned int slot, uint32_t hash, FVM_Object &pair);


    /* [GC:] EN: Unlink a live slot without allocation or access to the managed key.
     * RU: Отсоединить живой slot без выделения памяти и доступа к управляемому ключу. */
    void erase(unsigned int slot);
};
}
#endif

/* Copyright (c) 2026 bhgv
 * EN: Bounded native ByteArray registry and short access scopes.
 * RU: Ограниченный нативный реестр ByteArray и короткие области доступа.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_SHARED_HPP
#define FVM_AVM2_BYTE_ARRAY_SHARED_HPP
#include "byte_array.hpp"
#include "channel_sync.h"

namespace fvm_avm2
{
const size_t SharedByteLimit = 64U; /* Never reused group slots / Не переиспользуемые слоты. */


/* EN: Slot data lives until arena destruction, no heap references.
 * RU: Данные слота живут до удаления арены, без ссылок в кучи. */
struct SharedByteSlot
{
    Bytes data;          /* Stable backing container / Стабильный буфер. */
    size_t subscribers;  /* Facades with domainMemory subscriptions / Представления с подписками. */
    SharedByteSlot() : subscribers(0) {}
};


/* EN: Arena owned by one group and all attached facades. One native lock protects
 * every slot, capacity accounting and reference count. No guest calls while locked.
 * RU: Арена принадлежит группе и привязанным представлениям. Один нативный lock
 * защищает слоты, ёмкости и счётчик ссылок. Без гостевых вызовов под lock. */
class SharedByteArena
{
    FVM_PortSync *sync_;                 /* Native mutex / Нативный мьютекс. */
    SharedByteSlot slots_[SharedByteLimit]; /* Fixed slots / Фиксированные слоты. */
    size_t count_;                     /* Published slots / Опубликованные слоты. */
    size_t references_;                /* Group and facades / Группа и представления. */
    size_t retained_;                  /* Allocated byte capacities / Выделенные ёмкости. */
    size_t limit_;                     /* Total capacity bound / Общий предел ёмкости. */
    SharedByteArena(const SharedByteArena &);
    SharedByteArena &operator=(const SharedByteArena &);
    ~SharedByteArena();
    friend class ByteArrayReadAccess;
    friend class ByteArrayWriteAccess;
    friend struct ByteArray;

  public:
    /* EN: Start an empty registry with one group reference, bounded in bytes.
     * RU: Создать пустой реестр с одной ссылкой группы и лимитом байт. */
    explicit SharedByteArena(size_t limit);

    /* EN: Check lock creation. / RU: Проверить создание lock. */
    bool ready() const { return sync_ != 0; }

    /* EN: Release group/facade ref; deletion after unlock on last reference.
     * RU: Освободить ссылку группы/объекта; удалить после unlock при последней. */
    void release();

    /* EN: Move local bytes into a fresh slot, retain for facade, enforce total cap.
     * RU: Перенести локальные байты в новый слот, удержать для объекта, проверить лимит. */
    FVM_Result publish(Bytes &data, bool subscribed, size_t &id);

    /* EN: Retain an existing slot for a new owner-local facade.
     * RU: Удержать существующий слот для нового локального объекта. */
    FVM_Result retain_slot(size_t id);

    /* EN: Add/remove one facade subscription (lock held internally).
     * RU: Добавить/удалить подписку одного объекта (внутренний lock). */
    FVM_Result subscribe(size_t id);
    void unsubscribe(size_t id);
};


/* EN: Keep an already-local facade local during potentially reentrant codecs.
 * RU: Сохранить локальным объект на время потенциально реентерабельного кодека. */
class ByteArrayLocalScope
{
    ByteArray &bytes_; /* Borrowed owner state / Локальное состояние. */
    ByteArrayLocalScope(const ByteArrayLocalScope &);
    ByteArrayLocalScope &operator=(const ByteArrayLocalScope &);

  public:
    /* EN: Add temporary local borrow. / RU: Добавить временное локальное заимствование. */
    explicit ByteArrayLocalScope(ByteArray &bytes) : bytes_(bytes) { ++bytes_.local_borrows_; }
    /* EN: Release temporary borrow. / RU: Снять временное заимствование. */
    ~ByteArrayLocalScope() { --bytes_.local_borrows_; }
};


/* EN: Scoped read of local data or shared slot. No allocations in guest heaps,
 * callback dispatch or other arenas while held. Never let a data pointer escape.
 * RU: Чтение локальных данных либо общего слота в области. Без выделения в кучах,
 * callback и других аренах под lock. Указатель не выходит за область. */
class ByteArrayReadAccess
{
  protected:
    const ByteArray &bytes_; /* Borrowed rooted facade / Удерживаемый объект. */
    SharedByteArena *arena_;  /* Retained by facade / Удерживается объектом. */
    ByteArrayReadAccess(const ByteArrayReadAccess &);
    ByteArrayReadAccess &operator=(const ByteArrayReadAccess &);

  public:
    /* EN: Lock arena only for shared storage. / RU: Захватить lock только для общей памяти. */
    explicit ByteArrayReadAccess(const ByteArray &bytes);
    ~ByteArrayReadAccess();

    /* EN: Borrow stable data until scope exit. / RU: Заимствовать данные до выхода. */
    const Bytes &data() const;

    /* EN: Visible bytes from cursor. / RU: Видимые байты от курсора. */
    size_t available() const;
};


/* EN: Mutable scoped storage, same lock as readers; resize charges native work
 * and accounts for aggregate capacity. FVM_INVALID_ARGUMENT means shared floor.
 * RU: Изменяемая память с тем же lock; resize учитывает работу и общую ёмкость.
 * FVM_INVALID_ARGUMENT означает нарушение общего минимума. */
class ByteArrayWriteAccess : public ByteArrayReadAccess
{
    ByteArray &writable_; /* Borrowed owner facade / Локальный объект. */

  public:
    /* EN: Borrow rooted facade and acquire arena when shared.
     * RU: Заимствовать удерживаемый объект и захватить арену при привязке. */
    explicit ByteArrayWriteAccess(ByteArray &bytes) : ByteArrayReadAccess(bytes), writable_(bytes) {}

    /* EN: Mutable bytes; never resize shared data through this reference.
     * RU: Изменяемые байты; не менять размер общей памяти через ссылку. */
    Bytes &data();

    /* EN: Resize while locked, preserve shared subscriber floor; native limits.
     * RU: Изменить размер под lock, сохранить минимум подписок и лимиты. */
    FVM_Result resize(Script &script, size_t size);
};
}
#endif

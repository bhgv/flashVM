/* Copyright (c) 2026 bhgv
 * [GC:] EN: Observe a managed object from an owner-thread native resource.
 * RU: Наблюдать управляемый объект из нативного ресурса потока владельца.
 */
#ifndef FVM_GC_WEAK_OBJECT_HPP
#define FVM_GC_WEAK_OBJECT_HPP
#include "flashvm/flashvm.h"


/* [GC:] EN: An intrusive, non-owning edge. Destroy the edge before its context.
 * RU: Встроенная невладеющая ссылка. Ссылка освобождается до своего контекста. */
class FVM_WeakObjectRef
{
    FVM_WeakObjectRef **link_; /* Slot that points to this edge. */
    FVM_WeakObjectRef *next_;  /* Next weak edge on the same context. */
    FVM_Object *object_;      /* Borrowed object, cleared by its owner collector. */
    FVM_Object *holder_;      /* Optional object owning this handle until resource release. */
    unsigned long slot_;      /* Private value to drop when the target dies. */

    void (*expired_)(FVM_Object &); /* [GC:] Optional owner-only notification after dropping the slot. */

    FVM_WeakObjectRef(const FVM_WeakObjectRef &);
    FVM_WeakObjectRef &operator=(const FVM_WeakObjectRef &);

  public:


    /* [GC:] EN: Observe object on its owning thread without pinning it.
     * An optional same-context holder must own this handle as its resource
     * and destroy it before retirement. Expiry erases its private indexed slot.
     * If set, expired may update native metadata on the surviving holder.
     * It must not allocate, throw, unlink handles or invoke guest code.
     * RU: Наблюдать object в потоке владельца без закрепления. Необязательный
     * holder из того же контекста владеет ссылкой как ресурсом и освобождает
     * её до удаления объекта. При потере цели удаляется закрытая ячейка slot.
     * Функция expired может обновить метаданные живого holder без выделений
     * памяти, исключений, удаления ссылок и вызовов гостевого кода. */
    explicit FVM_WeakObjectRef(FVM_Object &object, FVM_Object *holder = 0, unsigned long slot = 0,
                               void (*expired)(FVM_Object &) = 0);


    /* [GC:] EN: Unlink this edge without dereferencing its target.
     * RU: Отсоединить ссылку без обращения к её цели. */
    ~FVM_WeakObjectRef();


    /* [GC:] EN: Borrow the target until the next collection, or return null.
     * RU: Заимствовать цель до следующей сборки либо вернуть ноль. */
    FVM_Object *get() const;


    /* [GC:] EN: Clear weak edges to unmarked objects after the final remark.
     * Called on context's owner before it detaches dead objects.
     * RU: Очистить слабые ссылки на непомеченные объекты после перемаркировки.
     * Вызывается владельцем context до отсоединения мёртвых объектов. */
    static void sweep(FVM_Context &context);
};
#endif

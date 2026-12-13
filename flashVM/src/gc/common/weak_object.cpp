/* Copyright (c) 2026 bhgv
 * [GC:] EN: Register native weak edges and clear them before the heap is swept.
 * RU: Регистрировать слабые нативные ссылки и очищать их перед освобождением кучи.
 */
#include "weak_object.hpp"
#include "../../core/runtime.hpp"


/* [GC:] EN/RU: See weak_object.hpp. / См. weak_object.hpp. */
FVM_WeakObjectRef::FVM_WeakObjectRef(FVM_Object &object)
    : link_(&object.owner->gc_weak_objects), next_(*link_), object_(&object)
{
    if (next_)
    {
        next_->link_ = &next_;
    }
    *link_ = this;
}


/* [GC:] EN/RU: See weak_object.hpp. / См. weak_object.hpp. */
FVM_WeakObjectRef::~FVM_WeakObjectRef()
{
    *link_ = next_;
    if (next_)
    {
        next_->link_ = link_;
    }
}


/* [GC:] EN/RU: See weak_object.hpp. / См. weak_object.hpp. */
FVM_Object *FVM_WeakObjectRef::get() const
{
    return object_;
}


/* [GC:] EN/RU: See weak_object.hpp. / См. weak_object.hpp. */
void FVM_WeakObjectRef::sweep(FVM_Context &context)
{
    for (FVM_WeakObjectRef *edge = context.gc_weak_objects; edge; edge = edge->next_)
    {
        if (edge->object_ && !edge->object_->gc_marked)
        {
            edge->object_ = 0;
        }
    }
}

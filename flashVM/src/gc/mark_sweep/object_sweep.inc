/* Copyright (c) 2027 bhgv
 * [GC:] EN: Compact the live heap and publish its immutable slot directory.
 * RU: Уплотнить живые объекты и опубликовать неизменяемые номера слотов.
 */


/* [GC:] EN: Reuse the unchanged prefix and detach dead entries in order.
 * RU: Использовать прежний префикс и отсоединить мёртвые записи по порядку. */
static unsigned long compact_objects(FVM_Context *context, FVM_GCRetirement *retired, size_t first_dead)
{
    FVM_WeakObjectRef::sweep(*context);
    if (!context->objects.empty() && context->objects.back()->gc_slot != context->objects.size() - 1)
    {
        /* [GC:] Exact publication kept the old identities. A regular pass can
         * rebase them while compacting. / При штатном проходе уплотнить номера. */
        first_dead = 0;
    }
    unsigned long freed = 0;
    size_t kept = first_dead;
    const bool versioned_heap = context->object_pages.size() == context->objects.size();
    FVM_GCHeapPages pages(context->object_pages, versioned_heap ? first_dead : 0);
    for (size_t i = first_dead; i < context->objects.size(); ++i)
    {
        FVM_Object *object = context->objects[i];
        if (object->gc_marked)
        {
            object->gc_slot = kept;
            if (kept != i)
            {
                context->objects[kept] = object;
            }
            if (versioned_heap)
            {
                pages.append(object, kept);
            }
            ++kept;
            continue;
        }
        if (context->avm2_sampler)
        {
            fvm_sampler_release(*context, *object);
        }
        if (retired)
        {
            retired->objects.push_back(object);
        }
        else
        {
            delete object;
        }
        ++freed;
    }
    context->objects.resize(kept);
    if (versioned_heap)
    {
        context->object_pages.swap(pages);
        if (retired)
        {
            retired->object_pages.swap(pages);
        }
    }
    return freed;
}

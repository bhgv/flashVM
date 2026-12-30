/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise checked property stores rooted solely on a native C stack.
 * RU: Проверить свойства объекта, удерживаемого только нативным C-стеком.
 */


/* [GC:] EN: Track whether a changed script slot was visited independently.
 * RU: Учитывать отдельный обход изменившегося слота скрипта. */
struct DomainRefs
{
    const FVM_GCReferencePages *linked; /* Stable projection already accepted. */
    FVM_Object *slot;                   /* Target in the changed projection. */
    bool seen;                          /* Whether the target was traced. */
};


/* [GC:] EN: Record slot when the collector visits it.
 * RU: Отметить целевой слот при обходе сборщиком. */
void visit_slot(void *data, FVM_Object *object)
{
    DomainRefs &refs = *static_cast<DomainRefs *>(data);
    refs.seen = refs.seen || refs.slot == object;
}


/* [GC:] EN: Certify only the first projection. / RU: Принять только первую версию. */
bool unchanged_links(void *data, const FVM_GCReferencePages &pages)
{
    return static_cast<DomainRefs *>(data)->linked == &pages;
}


/* [GC:] EN: The owner accepts the domain's static links but must still see
 * the current target in an independently versioned script slot.
 * RU: Владелец принимает прежние связи домена, но обязан увидеть текущую
 * ссылку из независимо версионируемого слота скрипта. */
bool domain_versions(FVM_Context *context)
{
    FVM_AVM2Movie plan;
    plan.enabled = true;
    plan.swf_version = 9;
    plan.entries.resize(1);
    FVM_Object *domain = 0;
    if (fvm_avm2_make_domain(context, plan, &domain) != FVM_OK || !domain)
    {
        return false;
    }
    FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
    if (!movie.linked_references.valid() || !movie.live_references.valid())
    {
        return true;
    }
    const FVM_Value library = object(context);
    const FVM_GCReferences link = {library.object, 0, 0};
    movie.linked_references.store(0, link);
    movie.library = library.object;
    movie.entries[0].state.values.resize(1);
    const FVM_Value target = object(context);
    fvm_avm2::store_script_value(movie, 0, 0, target);
    DomainRefs refs = {&movie.linked_references, target.object, false};
    const FVM_GCVisitor visitor = {&refs, visit_slot, 0, unchanged_links};
    fvm_avm2_visit_domain(domain, visitor);
    return refs.seen;
}


/* [GC:] EN: Publish both candidates from an owner-affine release.
 * RU: Сделать оба кандидата достижимыми из нативного обработчика. */
void publish_from_release(void *borrowed)
{
    FVM_Object *reach = static_cast<FVM_Object *>(borrowed);
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = reach;
    const FVM_Value *bitmap = reach->indexed.get(1);
    if (bitmap && !bitmap->object->resource && !bitmap->object->release_resource)
    {
        fvm_set_global(reach->owner, "retiredBitmap", bitmap);
    }
    fvm_set_global(reach->owner, "resurrected", &value);
}


/* [GC:] EN: Observe a queued result without calling into the owner.
 * RU: Принять уведомление о результате без доступа к владельцу. */
void detached_wake(void *)
{
}


/* [GC:] EN: Drive each native GC turn until the release requests revalidation.
 * Only the test sleeps. The queued verification must leave all shells intact.
 * RU: Дойти до запроса перепроверки после освобождения. Ожидает только тест.
 * При передаче запроса в фоне все оболочки ещё должны существовать. */
bool await_remark(FVM_Context *context)
{
    const size_t count = context->objects.size();
    for (unsigned attempt = 0; attempt < 3000; ++attempt)
    {
        if (fvm_gc_background_step(context, 0) != FVM_OK)
        {
            return false;
        }
        if (context->gc_background.remark_depth)
        {
            FVM_GCBackgroundStats stats;
            fvm_gc_background_stats(context, &stats);
            return stats.pending && !stats.completed && !stats.detached && context->objects.size() == count;
        }
        fvm_port_thread_sleep_us(1000);
    }
    return false;
}


/* [GC:] EN: Allocate one string after sampling, before its object's row is
 * visited. A retained version can protect the row while leaving that string to
 * the owner. The raw write in a separate object also tests the legacy path.
 * RU: Выделить строку после снимка до обхода записи её объекта. Версия может
 * сохранить запись, оставив проверку строки владельцу. Прямая запись в другой
 * объект проверяет совместимость со старым доступом. */
bool published_properties(FVM_Context *context, FVM_Stack *stack, bool deferred)
{
    if (!context->native_lease_refs.valid())
    {
        return true;
    }
    if (fvm_gc_mode(context, 100) != FVM_OK || fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) != FVM_OK)
    {
        return false;
    }
    const unsigned short units[] = {'a', 'b', 'c'};
    FVM_Value old_text, late_text;
    if (fvm_value_string_utf16(context, units, 3, &old_text) != FVM_OK)
    {
        return false;
    }
    for (size_t i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 2; ++i)
    {
        object(context);
    }
    const FVM_Value holder = object(context);
    const FVM_Value legacy = object(context);
    const FVM_Value child = object(context);
    const FVM_Value resurrected = object(context);
    const FVM_Value leaf = object(context);
    FVM_Value bitmap;
    fvm_detail::vector<unsigned char> rgba(4);
    if (fvm_bitmap_create_pixels(context, 1, 1, true, rgba, &bitmap) != FVM_OK)
    {
        return false;
    }
    const FVM_Value resource = object(context);
    resurrected.object->indexed.set(0, leaf);
    resurrected.object->indexed.set(1, bitmap);
    if (fvm_stack_push(stack, &holder) != FVM_OK || fvm_stack_push(stack, &legacy) != FVM_OK ||
        fvm_userdata_attach(context, resource.object, resurrected.object, publish_from_release) != FVM_OK)
    {
        return false;
    }
    const fvm_detail::string name("text");
    holder.object->properties.set(name, old_text);
    FVM_Value scalar;
    fvm_value_number(&scalar, 7);
    for (unsigned long i = 0; i <= FVM_GC_CAPTURE_ENTRY_LIMIT; ++i)
    {
        holder.object->indexed.set(i, scalar);
    }
    holder.object->indexed.set(0, child);
    legacy.object->properties.set(name, scalar);
    FVM_Value &borrowed = legacy.object->properties[name];
    const int token = 0;
    if (fvm_gc_background_activation(context, &token) != FVM_OK || !context->gc_background.graph ||
        context->gc_background.graph->captured || fvm_value_string_utf16(context, units, 3, &late_text) != FVM_OK)
    {
        return false;
    }
    context->gc_background.frame = 0;
    ++late_text.string;
    --late_text.string_size;
    holder.object->properties.set(name, late_text);
    borrowed = child;
    FVM_Object *next_cycle = 0;
    if (deferred)
    {
        fvm_gc_background_notify(context, detached_wake, 0);
        fvm_gc_background_defer_remarks(context);
        if (!await_remark(context))
        {
            return false;
        }
        next_cycle = object(context).object;
    }
    FVM_GCBackgroundStats stats;
    const unsigned long passes = deferred ? 2 : 1;
    if (!finish(context, deferred ? 0 : &token, 1, stats) || stats.omitted_rows || stats.versioned_edges < 2 ||
        !stats.versioned_roots || stats.validation_passes != passes || stats.submitted != passes || stats.reused_versions < 2 ||
        !holder.object->properties.versioned() || legacy.object->properties.versioned())
    {
        return false;
    }
    const FVM_Value *text = holder.object->properties.get(name);
    const FVM_Value *indexed = holder.object->indexed.get(0);
    if (next_cycle && std::find(context->objects.begin(), context->objects.end(), next_cycle) == context->objects.end())
    {
        return false;
    }
    FVM_Value after, rescued_bitmap;
    if (fvm_get_global(context, "resurrected", &after) != FVM_OK || after.type != FVM_VALUE_OBJECT ||
        after.object != resurrected.object || !after.object->indexed.get(0) ||
        after.object->indexed.get(0)->object != leaf.object ||
        fvm_get_global(context, "retiredBitmap", &rescued_bitmap) != FVM_OK ||
        rescued_bitmap.type != FVM_VALUE_OBJECT || rescued_bitmap.object != bitmap.object || bitmap.object->resource)
    {
        return false;
    }
    return text && text->type == FVM_VALUE_STRING && text->string_size == 2 &&
        context->string_allocations.find(reinterpret_cast<size_t>(text->string - 1)) != context->string_allocations.end() &&
        std::memcmp(text->string, "bc", 2) == 0 && indexed && indexed->object == child.object &&
        borrowed.object == child.object;
}

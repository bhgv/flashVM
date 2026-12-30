/* Copyright (c) 2026 bhgv
 * [GC:] EN: Enumerate the same strong roots and edges for every collector pass.
 * RU: Единый обход сильных корней и ссылок для всех проходов сборщика.
 */
#include "edges.hpp"
#include "reference_pages.hpp"
#include "value_buffer.hpp"
#include "../../core/runtime.hpp"
#include "../../core/resource_kinds.h"
#include "../../standard/text_state.hpp"
#include "../../avm2/domain_resource.hpp"
#include "../../avm2/array_instance.hpp"
#include "../../avm2/vector_value.hpp"
#include "../../capi/variable_refs.hpp"


/* [GC:] EN: Report only actual object edges, avoiding calls for empty slots.
 * RU: Передать только существующие ссылки, пропуская вызовы для пустых ячеек. */
static void object_edge(const FVM_GCVisitor &visitor, FVM_Object *object)
{
    if (object)
    {
        visitor.object(visitor.state, object);
    }
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void FVM_GCVisitor::value(const FVM_Value &value) const
{
    if (value.type == FVM_VALUE_OBJECT)
    {
        object_edge(*this, value.object);
    }
    object_edge(*this, value.metatable);
    if (string && value.type == FVM_VALUE_STRING)
    {
        string(state, value.string);
    }
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
bool FVM_GCVisitor::publish(const FVM_GCReferencePages &pages) const
{
    if (!version || !pages.valid())
    {
        return false;
    }
    return !pages.has_references() || version(state, pages);
}


/* [GC:] EN: Visit a borrowed list of strong context roots using visitor.
 * RU: Передать visitor заимствованный список сильных корней контекста. */
static void objects(const fvm_detail::vector<FVM_Object *> &list, const FVM_GCVisitor &visitor)
{
    for (size_t i = 0; i < list.size(); ++i)
    {
        object_edge(visitor, list[i]);
    }
}


/* [GC:] EN: Visit a borrowed activation stack or native argument vector.
 * RU: Передать visitor значения заимствованного стека или нативных аргументов. */
static void values(const fvm_detail::vector<FVM_Value> &stack, const FVM_GCVisitor &visitor)
{
    for (size_t i = 0; i < stack.size(); ++i)
    {
        visitor.value(stack[i]);
    }
}


/* [GC:] EN: Visit capture roots in a borrowed table of native callbacks.
 * RU: Передать visitor корни захватов из заимствованной таблицы колбэков. */
template <typename Entry>
static void captures(const fvm_detail::map<fvm_detail::string, Entry> &table, const FVM_GCVisitor &visitor)
{
    typedef typename fvm_detail::map<fvm_detail::string, Entry>::const_iterator Iterator;
    for (Iterator entry = table.begin(); entry != table.end(); ++entry)
    {
        object_edge(visitor, entry->second.root);
    }
}


/* [GC:] EN: Publish or walk the projection. False means its writer fell back to live storage.
 * RU: Опубликовать либо обойти проекцию. False означает возврат к живому хранилищу. */
static bool trace_versions(const FVM_GCReferencePages &refs, const FVM_GCVisitor &visitor)
{
    if (!refs.valid())
    {
        return false;
    }
    if (!visitor.publish(refs))
    {
        refs.visit(visitor);
    }
    return true;
}


/* [GC:] EN: Publish the checked table's current reference version instead of
 * visiting any entries. The fallback runs only on the owning VM thread.
 * RU: Опубликовать текущую версию проверенной таблицы без обхода записей.
 * Запасной обход выполняется только владельцем VM. */
template <typename Key>
static void properties(const FVM_GCPropertyValues<Key> &table, const FVM_GCVisitor &visitor)
{
    if (table.versioned())
    {
        const FVM_GCReferencePages *refs = table.references();
        if (refs && !visitor.publish(*refs))
        {
            refs->visit(visitor);
        }
        return;
    }
    typedef typename FVM_GCPropertyValues<Key>::entry Entry;
    for (const Entry *entry = table.read_entries(); entry; entry = entry->next)
    {
        visitor.value(entry->second);
    }
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void fvm_gc_visit_roots(const FVM_Context *context, const FVM_GCVisitor &visitor)
{
    object_edge(visitor, context->global);
    object_edge(visitor, context->script_callee);
    object_edge(visitor, context->script_this);
    for (const FVM_ThisCell *cell = context->script_this_cell; cell; cell = cell->previous)
    {
        visitor.value(cell->value);
    }
    for (unsigned int i = 0; i < FVM_EXEC_GLOBAL_REGISTER_COUNT; ++i)
    {
        visitor.value(context->avm1_global_registers[i]);
    }
    object_edge(visitor, context->array_builtin_prototype);
    object_edge(visitor, context->object_builtin_prototype);
    object_edge(visitor, context->avm1_trace.root);
    object_edge(visitor, context->avm1_url.root);
    object_edge(visitor, context->avm1_base_clip);
    object_edge(visitor, context->avm1_target_clip);
    object_edge(visitor, context->swf_root);
    for (unsigned int i = 0; i < FVM_STAGE_VIDEO_MAX_PLANES; ++i)
    {
        object_edge(visitor, context->stage_video.sources[i].object);
    }
    object_edge(visitor, context->avm2_pending);
    object_edge(visitor, context->avm2_font_registry);
    objects(context->avm2_loads, visitor);
    object_edge(visitor, context->swf_levels);
    object_edge(visitor, context->drag_clip);
    object_edge(visitor, context->audio_manager);
    object_edge(visitor, context->audio_names);
    object_edge(visitor, context->game_input_devices);
    object_edge(visitor, context->keyboard_focus);
    objects(context->keyboard_listeners, visitor);
    objects(context->selection_listeners, visitor);
    objects(context->mouse_listeners, visitor);
    object_edge(visitor, context->calling_constructor);
    object_edge(visitor, context->calling_function);
    object_edge(visitor, context->calling_owner);
    objects(context->joining_arrays, visitor);
    objects(context->lexical_scopes, visitor);
    objects(context->watch_running, visitor);
    /* [GC:] EN: Retain active leases across name replacement. RU: Сохранить привязки при замене имён. */
    if (!trace_versions(context->native_lease_refs, visitor))
    {
        typedef fvm_detail::map<unsigned long, FVM_Object *>::const_iterator Lease;
        for (Lease binding = context->native_leases.begin(); binding != context->native_leases.end(); ++binding)
        {
            object_edge(visitor, binding->second);
        }
    }
    if (!trace_versions(context->native_wrapper_refs, visitor))
    {
        typedef fvm_detail::map<fvm_detail::string, FVM_Object *>::const_iterator Function;
        for (Function entry = context->function_objects.begin(); entry != context->function_objects.end(); ++entry)
        {
            object_edge(visitor, entry->second);
        }
    }
    if (context->exception_pending)
    {
        visitor.value(context->exception_value);
    }
    if (!trace_versions(context->native_stack_refs, visitor))
    {
        captures(context->stack_functions, visitor);
    }
    if (!trace_versions(context->native_function_refs, visitor))
    {
        captures(context->functions, visitor);
    }
    if (!trace_versions(context->native_constructor_refs, visitor))
    {
        captures(context->constructors, visitor);
    }
    for (size_t i = 0; i < context->gc_stacks.size(); ++i)
    {
        const FVM_GCValueBuffer &stack = *context->gc_stacks[i];
        if (!visitor.publish(stack.references()))
        {
            values(stack.values(), visitor);
        }
    }
    typedef fvm_detail::map<unsigned long, FVM_ScheduledCall *>::const_iterator Timer;
    for (Timer entry = context->scheduled_calls.begin(); entry != context->scheduled_calls.end(); ++entry)
    {
        values(entry->second->values, visitor);
    }
    for (const FVM_GCRootFrame *frame = context->gc_frames; frame; frame = frame->previous)
    {
        object_edge(visitor, frame->receiver);
        if (frame->stack && (!frame->published || !visitor.publish(*frame->published)))
        {
            values(*frame->stack, visitor);
        }
        if (frame->locals)
        {
            const fvm_detail::map<fvm_detail::string, FVM_Value> &locals = *frame->locals;
            typedef fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator Local;
            for (Local entry = locals.begin(); entry != locals.end(); ++entry)
            {
                visitor.value(entry->second);
            }
        }
    }
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
size_t fvm_gc_edge_entries(const FVM_Object *object, bool versions)
{
    const size_t domain = object->resource_kind == FVM_RESOURCE_AVM2_DOMAIN ? fvm_avm2_domain_edges(object, versions) : 0;
    return domain + fvm_avm2::vector_edges(object, versions) + (fvm_avm2::array_instance_fields(object) != 0) + object->method_values.size() + object->watchers.size() + object->accessors.size() +
        object->implemented_interfaces.size() + object->methods.size() + object->metamethods.size() +
        (versions && object->properties.versioned() ? 0 : object->properties.size()) +
        (versions && object->indexed.versioned() ? 0 : object->indexed.size());
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void fvm_gc_visit_edges(const FVM_Object *object, const FVM_GCVisitor &visitor)
{
    if (object->resource_kind == FVM_RESOURCE_AVM2_DOMAIN)
    {
        fvm_avm2_visit_domain(object, visitor);
    }
    if (object->resource_kind == FVM_RESOURCE_AVM2_VECTOR)
    {
        fvm_avm2::visit_vector(object, visitor);
    }
    if (visitor.string && object->resource_kind == FVM_RESOURCE_TEXT_FIELD)
    {
        visitor.string(visitor.state, fvm_textfield_string_root(object));
    }
    if (object->resource_result_valid)
    {
        visitor.value(object->resource_result);
    }
    if (object->resource_kind == FVM_RESOURCE_VARIABLE_REF)
    {
        object_edge(visitor, fvm_variable_ref_domain(object));
    }
    object_edge(visitor, object->callable.root);
    object_edge(visitor, object->invocable.root);
    object_edge(visitor, object->script_body.capture);
    object_edge(visitor, object->constructable.root);
    object_edge(visitor, fvm_avm2::array_instance_fields(object));
    typedef fvm_detail::map<fvm_detail::string, FVM_Object *>::const_iterator Method;
    for (Method entry = object->method_values.begin(); entry != object->method_values.end(); ++entry)
    {
        object_edge(visitor, entry->second);
    }
    for (Method entry = object->watchers.begin(); entry != object->watchers.end(); ++entry)
    {
        object_edge(visitor, entry->second);
    }
    captures(object->accessors, visitor);
    object_edge(visitor, object->prototype);
    objects(object->implemented_interfaces, visitor);
    object_edge(visitor, object->metatable);
    captures(object->methods, visitor);
    captures(object->metamethods, visitor);
    properties(object->properties, visitor);
    properties(object->indexed, visitor);
}

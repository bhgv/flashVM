/* Copyright (c) 2026 bhgv
 * [GC:] EN: Enumerate the same strong roots and edges for every collector pass.
 * RU: Единый обход сильных корней и ссылок для всех проходов сборщика.
 */
#include "edges.hpp"
#include "../../core/runtime.hpp"
#include "../../standard/text_state.hpp"


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void FVM_GCVisitor::value(const FVM_Value &value) const
{
    if (value.type == FVM_VALUE_OBJECT)
    {
        object(state, value.object);
    }
    object(state, value.metatable);
    if (string && value.type == FVM_VALUE_STRING)
    {
        string(state, value.string);
    }
}


/* [GC:] EN: Visit a borrowed list of strong context roots using visitor.
 * RU: Передать visitor заимствованный список сильных корней контекста. */
static void objects(const fvm_detail::vector<FVM_Object *> &list, const FVM_GCVisitor &visitor)
{
    for (size_t i = 0; i < list.size(); ++i)
    {
        visitor.object(visitor.state, list[i]);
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
        visitor.object(visitor.state, entry->second.root);
    }
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void fvm_gc_visit_roots(const FVM_Context *context, const FVM_GCVisitor &visitor)
{
    visitor.object(visitor.state, context->global);
    visitor.object(visitor.state, context->script_callee);
    visitor.object(visitor.state, context->script_this);
    for (const FVM_ThisCell *cell = context->script_this_cell; cell; cell = cell->previous)
    {
        visitor.value(cell->value);
    }
    for (unsigned int i = 0; i < FVM_EXEC_GLOBAL_REGISTER_COUNT; ++i)
    {
        visitor.value(context->avm1_global_registers[i]);
    }
    visitor.object(visitor.state, context->array_builtin_prototype);
    visitor.object(visitor.state, context->object_builtin_prototype);
    visitor.object(visitor.state, context->avm1_trace.root);
    visitor.object(visitor.state, context->avm1_url.root);
    visitor.object(visitor.state, context->avm1_base_clip);
    visitor.object(visitor.state, context->avm1_target_clip);
    visitor.object(visitor.state, context->swf_root);
    visitor.object(visitor.state, context->drag_clip);
    visitor.object(visitor.state, context->keyboard_focus);
    objects(context->keyboard_listeners, visitor);
    objects(context->selection_listeners, visitor);
    objects(context->mouse_listeners, visitor);
    visitor.object(visitor.state, context->calling_constructor);
    visitor.object(visitor.state, context->calling_function);
    visitor.object(visitor.state, context->calling_owner);
    objects(context->joining_arrays, visitor);
    objects(context->lexical_scopes, visitor);
    objects(context->watch_running, visitor);
    typedef fvm_detail::map<fvm_detail::string, FVM_Object *>::const_iterator Function;
    for (Function entry = context->function_objects.begin(); entry != context->function_objects.end(); ++entry)
    {
        visitor.object(visitor.state, entry->second);
    }
    if (context->exception_pending)
    {
        visitor.value(context->exception_value);
    }
    captures(context->stack_functions, visitor);
    captures(context->functions, visitor);
    captures(context->constructors, visitor);
    for (size_t i = 0; i < context->gc_stacks.size(); ++i)
    {
        values(*context->gc_stacks[i], visitor);
    }
    typedef fvm_detail::map<unsigned long, FVM_ScheduledCall *>::const_iterator Timer;
    for (Timer entry = context->scheduled_calls.begin(); entry != context->scheduled_calls.end(); ++entry)
    {
        values(entry->second->values, visitor);
    }
    for (const FVM_GCRootFrame *frame = context->gc_frames; frame; frame = frame->previous)
    {
        visitor.object(visitor.state, frame->receiver);
        if (frame->stack)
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
size_t fvm_gc_edge_entries(const FVM_Object *object)
{
    return object->method_values.size() + object->watchers.size() + object->accessors.size() +
        object->implemented_interfaces.size() + object->methods.size() + object->metamethods.size() +
        object->properties.size() + object->indexed.size();
}


/* [GC:] EN/RU: See edges.hpp. / См. edges.hpp. */
void fvm_gc_visit_edges(const FVM_Object *object, const FVM_GCVisitor &visitor)
{
    if (visitor.string)
    {
        visitor.string(visitor.state, fvm_textfield_string_root(object));
    }
    if (object->resource_result_valid)
    {
        visitor.value(object->resource_result);
    }
    visitor.object(visitor.state, object->callable.root);
    visitor.object(visitor.state, object->invocable.root);
    visitor.object(visitor.state, object->script_body.capture);
    visitor.object(visitor.state, object->constructable.root);
    typedef fvm_detail::map<fvm_detail::string, FVM_Object *>::const_iterator Method;
    for (Method entry = object->method_values.begin(); entry != object->method_values.end(); ++entry)
    {
        visitor.object(visitor.state, entry->second);
    }
    for (Method entry = object->watchers.begin(); entry != object->watchers.end(); ++entry)
    {
        visitor.object(visitor.state, entry->second);
    }
    captures(object->accessors, visitor);
    visitor.object(visitor.state, object->prototype);
    objects(object->implemented_interfaces, visitor);
    visitor.object(visitor.state, object->metatable);
    captures(object->methods, visitor);
    captures(object->metamethods, visitor);
    typedef fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator Property;
    for (Property entry = object->properties.begin(); entry != object->properties.end(); ++entry)
    {
        visitor.value(entry->second);
    }
    typedef fvm_detail::map<unsigned long, FVM_Value>::const_iterator Index;
    for (Index entry = object->indexed.begin(); entry != object->indexed.end(); ++entry)
    {
        visitor.value(entry->second);
    }
}

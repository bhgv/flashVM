/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish worker-local class objects and restore their already-entered static fields.
 * RU: Публиковать локальные для потока классы и восстанавливать уже записанные поля.
 */
#include "worker_classes.hpp"
#include "activation.hpp"
#include "domain_resource.hpp"
#include "domain_references.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "loader_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/swf.h"
#include "flashvm/table.h"
#include <new>

namespace fvm_avm2
{


/* EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
bool describe_worker_class(const FVM_AVM2Movie &movie, const FVM_Value &value, WorkerScope &out)
{
    const size_t index = class_index(movie, value);
    if (index != FVM_AVM2_NO_CLASS && movie.classes[index].scope.back().object == value.object)
    {
        out.kind = ClassScope;
        out.index = index;
        out.fields = 0;
        out.plan = 0;
        return true;
    }
    const GlobalNative builtin = builtin_class_id(movie.owner, value);
    if (builtin != NoNative)
    {
        out.kind = BuiltinScope;
        out.index = builtin;
        out.fields = 0;
        out.plan = 0;
        return true;
    }
    return false;
}


/* EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result describe_worker_scope(const FVM_AVM2Movie &movie, const FVM_Value &value,
                                 FVM_ExecutionWorkScope &work, WorkerScope &out, const WorkerPlanLookup *plans)
{
    if (describe_worker_class(movie, value, out))
    {
        return FVM_OK;
    }
    if (value.type != FVM_VALUE_OBJECT)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_AVM2Movie *foreign = fvm_avm2_class_domain(movie.owner, value);
    if (foreign)
    {
        const size_t ordinal = plans ? plans->index(foreign) : FVM_AVM2_NO_SLOT;
        if (ordinal == FVM_AVM2_NO_SLOT || !describe_worker_class(*foreign, value, out))
        {
            return FVM_UNSUPPORTED;
        }
        out.kind = ForeignClassScope;
        out.plan = ordinal;
        return FVM_OK;
    }
    for (size_t i = 0; i < movie.visible; ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const ScriptState &state = movie.entries[i].state;
        if ((state.ready || state.initializing) && state.values[0].object == value.object)
        {
            out.kind = GlobalScope;
            out.index = i;
            return FVM_OK;
        }
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result restore_worker_scope(Script &script, const WorkerScope &scope, FVM_Value &out, const WorkerPlanLookup *plans)
{
    if (scope.kind == GlobalScope)
    {
        out = script.movie.entries[scope.index].state.values[0];
    }
    else if (scope.kind == ClassScope || scope.kind == ForeignClassScope)
    {
        const FVM_AVM2Movie *plan = scope.kind == ClassScope ? &script.movie : (plans ? plans->at(scope.plan) : 0);
        if (!plan || scope.index >= plan->classes.size() || plan->classes[scope.index].scope.empty())
        {
            return FVM_INVALID_ARGUMENT;
        }
        out = plan->classes[scope.index].scope.back();
    }
    else
    {
        return script.read_class(static_cast<GlobalNative>(scope.index), out);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result read_worker_result_class(FVM_AVM2Movie &movie, const WorkerScope &scope,
                                    FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    using namespace fvm_movieclip_storage;
    const FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    if (scope.kind == BuiltinScope)
    {
        return builtin_class(movie, static_cast<GlobalNative>(scope.index), out);
    }
    if (scope.kind != ClassScope || scope.index >= movie.classes.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Class &klass = movie.classes[scope.index];
    if (klass.scope.empty())
    {
        FVM_Context *context = movie.owner;
        if (klass.entry >= movie.visible || !loader_scope_active(movie.resource) ||
            context->exception_pending || context->fault_pending)
        {
            return FVM_NOT_FOUND;
        }
        FVM_Object *root = 0;
        const FVM_Result found = private_object(movie.library, "root", root);
        if (found != FVM_OK)
        {
            return found;
        }
        FVM_ObjectRootScope retained(context, root);
        const unsigned long configured = context->runtime->config.memory_limit_bytes;
        const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
        Script owner(context, movie, klass.entry, root, work);
        const bool running = context->avm2_running;
        context->avm2_running = true;
        FVM_Result result;
        try
        {
            result = owner.initialize(limit, 0);
        }
        catch (const std::bad_alloc &)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        context->avm2_running = running;
        if (result != FVM_OK || klass.scope.empty())
        {
            return result == FVM_OK ? FVM_NOT_FOUND : result;
        }
    }
    out = klass.scope.back();
    return class_index(movie, out) == scope.index ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result WorkerClasses::capture(const FVM_AVM2Movie &movie, fvm_detail::vector<FVM_Value> &packet,
                                  WorkerSlots &slots, FVM_ExecutionWorkScope &work)
{
    for (size_t i = 0; i < movie.classes.size(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Class &klass = movie.classes[i];
        if (klass.scope.empty())
        {
            continue;
        }
        const Class *base = klass.base_class != FVM_AVM2_NO_CLASS ? &movie.classes[klass.base_class] :
            klass.external_base.movie ? &klass.external_base.movie->classes[klass.external_base.index] : 0;
        if (base && (base->scope.empty() || class_base_token(movie, i, *klass.scope.back().object) != base->scope.back().object))
        {
            return FVM_UNSUPPORTED;
        }
        Image image = {i, scopes_.size(), klass.scope.size(), fields_.size(), 0};
        for (size_t n = 0; n < image.scope_count; ++n)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            WorkerScope scope = {ClassScope, i, 0, 0};
            result = describe_worker_scope(movie, klass.scope[n], work, scope, slots.plans());
            if (result != FVM_OK)
            {
                return result;
            }
            scopes_.push_back(scope);
        }
        for (size_t slot = 0; slot < klass.statics.field_count; ++slot)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            const FVM_Value *value = stored_field(klass.scope.back().object, klass.statics.first_field + slot);
            if (!value)
            {
                continue;
            }
            WorkerScope alias;
            Field field = {slot, OmittedSlot, 0};
            if (describe_worker_class(movie, *value, alias))
            {
                field.kind = alias.kind == ClassScope ? ClassSlot : BuiltinSlot;
                field.source = alias.index;
            }
            else if (klass.unshared_statics.empty() || !klass.unshared_statics[slot])
            {
                bool portable = false;
                result = slots.accepts(*value, portable);
                if (result != FVM_OK)
                {
                    return result;
                }
                if (portable)
                {
                    if (packet.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
                    {
                        return FVM_OUT_OF_MEMORY;
                    }
                    field.kind = PacketSlot;
                    field.source = packet.size();
                    packet.push_back(*value);
                }
            }
            fields_.push_back(field);
        }
        image.field_count = fields_.size() - image.first_field;
        classes_.push_back(image);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result WorkerClasses::allocate(FVM_AVM2Movie &movie, size_t limit) const
{
    for (size_t i = 0; i < classes_.size(); ++i)
    {
        const Image &image = classes_[i];
        FVM_Object *object = 0;
        const FVM_Result result = allocate_class(movie, image.index, image.scope_count, limit, object);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_classes.hpp. / См. worker_classes.hpp. */
FVM_Result WorkerClasses::restore(FVM_AVM2Movie &movie, FVM_Object *root, FVM_Object *packet, size_t limit,
                                  FVM_ExecutionWorkScope &work, const WorkerPlanLookup &plans) const
{
    for (size_t i = 0; i < classes_.size(); ++i)
    {
        const Image &image = classes_[i];
        Class &klass = movie.classes[image.index];
        Script script(movie.owner, movie, klass.entry, root, work);
        for (size_t n = 0; n < image.scope_count; ++n)
        {
            const FVM_Result step = work.step();
            if (step != FVM_OK)
            {
                return step;
            }
            FVM_Value value = klass.scope[n];
            const FVM_Result result = restore_worker_scope(script, scopes_[image.first_scope + n], value, &plans);
            store_class_scope(movie, image.index, n, value);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        for (size_t n = 0; n < image.field_count; ++n)
        {
            const FVM_Result step = work.step();
            if (step != FVM_OK)
            {
                return step;
            }
            const Field &field = fields_[image.first_field + n];
            FVM_Value value;
            if (field.kind == PacketSlot)
            {
                const FVM_Result result = fvm_table_get_index(movie.owner, packet, field.source, &value);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            else if (field.kind == ClassSlot || field.kind == BuiltinSlot)
            {
                const WorkerScope alias = {field.kind == ClassSlot ? ClassScope : BuiltinScope, field.source, 0, 0};
                const FVM_Result result = restore_worker_scope(script, alias, value);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            else
            {
                if (klass.unshared_statics.empty())
                {
                    if (klass.statics.field_count > limit - movie.state_bytes)
                    {
                        return FVM_OUT_OF_MEMORY;
                    }
                    klass.unshared_statics.resize(klass.statics.field_count);
                    movie.state_bytes += klass.statics.field_count;
                }
                klass.unshared_statics[field.ordinal] = 1;
                fvm_value_undefined(&value);
            }
            restore_field(klass.scope.back().object, klass.statics.first_field + field.ordinal, value);
        }
    }
    return FVM_OK;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Materialize authored AVM2 classes and execute their initializers.
 * RU: Создавать классы AVM2 и выполнять их инициализаторы.
 */
#include "activation.hpp"
#include "scalar_classes.hpp"
#include "activation_slots.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "instance.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>
#include <limits>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::scope_receiver(const FVM_Value &receiver) const
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object)
    {
        return false;
    }
    if (receiver.object->owner == context &&
        (receiver.object->resource_kind == FVM_RESOURCE_OBJECT || receiver.object->resource_kind == FVM_RESOURCE_ARRAY))
    {
        return true;
    }
    if (owns(receiver) || receiver.object == load_object(movie.resource, NativeObject) || display_node(movie, receiver) || class_index(movie, receiver) != FVM_AVM2_NO_CLASS ||
        instance(movie, receiver).storage || activation_scope(movie, receiver))
    {
        return true;
    }
    for (size_t i = 0; i < entry_.state.display.size(); ++i)
    {
        const FVM_Value &base = entry_.state.display[i];
        if (base.type == FVM_VALUE_OBJECT && base.object == receiver.object)
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::read_class(GlobalNative id, FVM_Value &out)
{
    switch (id)
    {
    case NativeUndefined:
        fvm_value_undefined(&out);
        return FVM_OK;
    case NativeNaN:
        default_value(NumberType, out);
        return FVM_OK;
    case NativeInfinity:
        fvm_value_number(&out, std::numeric_limits<double>::infinity());
        return FVM_OK;
    default:
        break;
    }
    if (id == NativeMath || id == NativeEndian || id == NativeObjectEncoding || (id >= NativeLoader && id <= NativeProgressEvent) || core_class_type(id) != AnyType)
    {
        return builtin_class(movie, id, out);
    }
    if (id < NativeObject || id > NativeMovieClip)
    {
        return native_class(context, id, out);
    }
    if (entry_.state.display.empty())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value &value = entry_.state.display[id - NativeObject];
    if (value.type != FVM_VALUE_OBJECT)
    {
        FVM_Object *base = 0;
        const FVM_Result result = fvm_object_create(context, &base);
        if (result != FVM_OK)
        {
            return result;
        }
        value = object(base);
    }
    out = value;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::new_class(size_t index, const FVM_Value &base, const FVM_Value *outer, size_t outer_count,
                            const fvm_detail::vector<FVM_Value> &local, size_t available, unsigned int depth,
                            FVM_Value &out)
{
    Class &klass = movie.classes[index];
    bool correct_base;
    if (klass.interface_type)
    {
        correct_base = base.type == FVM_VALUE_NULL;
    }
    else if (klass.base_class != FVM_AVM2_NO_CLASS)
    {
        correct_base = class_index(movie, base) == klass.base_class;
    }
    else
    {
        FVM_Object *expected = klass.base == NativeObject ? load_object(movie.resource, NativeObject) :
            entry_.state.display[klass.base - NativeObject].object;
        correct_base = expected && base.type == FVM_VALUE_OBJECT && base.object == expected;
    }
    if (klass.entry != this->index || !klass.scope.empty() || !correct_base)
    {
        return FVM_ERROR;
    }
    const size_t captured = outer_count + local.size() + 1;
    if (captured > FVM_AVM2_CLASS_SCOPES || movie.methods[klass.static_init].outer_required > captured ||
        (!klass.interface_type && movie.methods[klass.instance_init].outer_required > captured))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t scope_bytes = captured * sizeof(FVM_Value);
    if (movie.state_bytes > available || scope_bytes > available - movie.state_bytes ||
        klass.statics.field_count > (available - movie.state_bytes - scope_bytes) / sizeof(Slots::entry))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t used = scope_bytes + klass.statics.field_count * sizeof(Slots::entry);
    FVM_Object *value = 0;
    FVM_Result result = fvm_object_create(context, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, value);
    value->resource_kind = FVM_RESOURCE_AVM2_CLASS;
    value->resource_result = object(movie.resource);
    value->resource_result_valid = true;
    value->indexed[FVM_AVM2_CLASS_INDEX_SLOT] = number(static_cast<double>(index));
    klass.scope.resize(captured);
    movie.state_bytes += used;
    for (size_t i = 0; i < outer_count; ++i)
    {
        klass.scope[i] = outer[i];
    }
    for (size_t i = 0; i < local.size(); ++i)
    {
        klass.scope[outer_count + i] = local[i];
    }
    klass.scope.back() = object(value);
    try
    {
        result = initialize_fields(movie, value, klass.statics, work);
        if (result == FVM_OK)
        {
            FVM_Value ignored;
            result = Activation::invoke(*this, klass.static_init, klass.scope.back(), 0, 0, available,
                                        depth, ignored, klass.scope.begin());
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        result = FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        out = klass.scope.back();
    }
    else
    {
        fvm_detail::vector<FVM_Value> empty;
        klass.scope.swap(empty);
        movie.state_bytes -= used;
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::class_operation(const Instruction &ins)
{
    if (ins.opcode == ConstructSuper)
    {
        FVM_AVM2Movie &movie = script_.movie;
        const size_t first = stack_.size() - ins.arguments - 1;
        const FVM_Value &receiver = stack_[first];
        const Instance target = instance(movie, receiver);
        if (!is_subclass(movie, target.index, method_.klass) || receiver.object != initial_receiver_)
        {
            return FVM_ERROR;
        }
        const size_t parent = movie.classes[method_.klass].base_class;
        FVM_Result result = FVM_OK;
        if (parent != FVM_AVM2_NO_CLASS)
        {
            const Class &base = movie.classes[parent];
            if (base.scope.empty())
            {
                return FVM_ERROR;
            }
            Script owner(script_.context, movie, base.entry, script_.root, script_.work);
            FVM_Value ignored;
            const FVM_Value *args = ins.arguments ? stack_.begin() + first + 1 : 0;
            result = invoke(owner, base.instance_init, receiver, ins.arguments, args, available_, depth_ + 1,
                            ignored, base.scope.begin());
        }
        if (result == FVM_OK)
        {
            stack_.resize(first);
        }
        return result;
    }
    FVM_Value klass;
    const FVM_Result result = script_.new_class(ins.index, stack_.back(), outer_, outer_count_, scopes_,
                                               available_, depth_ + 1, klass);
    if (result == FVM_OK)
    {
        stack_.back() = klass;
    }
    return result;
}
}

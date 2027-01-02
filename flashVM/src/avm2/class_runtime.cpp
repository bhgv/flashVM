/* Copyright (c) 2026 bhgv
 * [GC:] EN: Materialize authored AVM2 classes and execute their initializers.
 * RU: Создавать классы AVM2 и выполнять их инициализаторы.
 */
#include "native_library.hpp"
#include "abc_ids.h"
#include "global_functions.hpp"
#include "activation.hpp"
#include "array_instance.hpp"
#include "scalar_classes.hpp"
#include "external_classes.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "events.hpp"
#include "instance.hpp"
#include "domain_references.hpp"
#include "simple_button.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>
#include <limits>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::read_class(GlobalNative id, FVM_Value &out)
{
    if (global_function(id))
    {
        const FVM_Value cached = load_slot(movie.resource, id);
        if (cached.type == FVM_VALUE_OBJECT)
        {
            out = cached;
            return FVM_OK;
        }
        const FVM_Result result = bind_global_function(*this, id, out);
        if (result == FVM_OK)
        {
            movie.resource->indexed[id] = out;
        }
        return result;
    }
    if (library_namespace(id))
    {
        return library_namespace_value(*this, id, out);
    }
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
    if (builtin_class_defined(id))
    {
        return builtin_class(movie, id, out);
    }
    return native_class(context, id, out);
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
    else if (klass.external_base.movie)
    {
        correct_base = class_index(*klass.external_base.movie, base) == klass.external_base.index;
    }
    else
    {
        FVM_Object *expected = load_object(movie.resource, klass.base);
        correct_base = expected && base.type == FVM_VALUE_OBJECT && base.object == expected;
    }
    if (klass.entry != this->index || !correct_base)
    {
        return FVM_ERROR;
    }
    const size_t captured = outer_count + local.size() + 1;
    if (captured > FVM_AVM2_CLASS_SCOPES || movie.methods[klass.static_init].outer_required > captured ||
        (!klass.interface_type && movie.methods[klass.instance_init].outer_required > captured))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool primary = klass.scope.empty();
    FVM_Object *value = 0;
    FVM_Result result = allocate_class(movie, index, captured, available, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, value);
    const FVM_Value token = object(value);
    try
    {
        if (klass.base_class != FVM_AVM2_NO_CLASS || klass.external_base.movie)
        {
            value->indexed[FVM_AVM2_CLASS_BASE_TOKEN_SLOT] = base;
        }
        for (size_t i = 0; i < captured; ++i)
        {
            const FVM_Value &scope = i < outer_count ? outer[i] :
                i + 1 == captured ? token : local[i - outer_count];
            if (primary)
            {
                store_class_scope(movie, index, i, scope);
            }
            else
            {
                value->indexed[FVM_AVM2_CLASS_CAPTURE_FIRST_SLOT + i] = scope;
            }
        }
        result = initialize_fields(movie, value, klass.statics, work);
        if (result == FVM_OK)
        {
            FVM_Value ignored;
            result = Activation::invoke(*this, klass.static_init, token, 0, 0, available, depth, ignored);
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
        out = token;
    }
    else if (primary)
    {
        clear_class_scopes(movie, index);
        movie.state_bytes -= captured * sizeof(FVM_Value) + klass.statics.field_count * sizeof(Slots::entry);
    }
    else
    {
        value->indexed.erase(FVM_AVM2_CLASS_CAPTURE_COUNT_SLOT);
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
        const FVM_Result checked = check_property_receiver(receiver, 0, true);
        if (checked != FVM_OK)
        {
            return checked;
        }
        const Instance target = instance(movie, receiver);
        if (!is_subclass(movie, target.index, method_.klass) || receiver.object != initial_receiver_)
        {
            return raise_error(script_.context, NativeTypeError, "Incompatible super constructor receiver",
                               FVM_AVM2_COERCION_ERROR);
        }
        const ExternalBase parent = parent_class(movie, method_.klass);
        FVM_Result result = FVM_OK;
        if (parent.movie)
        {
            const Class &base = parent.movie->classes[parent.index];
            if (base.scope.empty())
            {
                return FVM_ERROR;
            }
            FVM_Object *root = script_.root;
            if (parent.movie != &movie)
            {
                result = private_object(parent.movie->library, "root", root);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            Script owner(script_.context, *parent.movie, base.entry, root, script_.work);
            FVM_Value ignored;
            const FVM_Value *args = ins.arguments ? stack_.begin() + first + 1 : 0;
            result = invoke(owner, base.instance_init, receiver, ins.arguments, args, available_, depth_ + 1, ignored);
        }
        else if (movie.classes[method_.klass].base == NativeArray)
        {
            result = initialize_array_base(script_, *receiver.object, ins.arguments,
                ins.arguments ? stack_.begin() + first + 1 : 0);
        }
        else if (movie.classes[method_.klass].base == NativeSimpleButton)
        {
            result = initialize_button(*receiver.object, ins.arguments,
                ins.arguments ? stack_.begin() + first + 1 : 0);
        }
        else if (event_constructor(movie.classes[method_.klass].base))
        {
            result = EventOperation(*this).initialize(*receiver.object, movie.classes[method_.klass].base,
                ins.arguments, ins.arguments ? stack_.begin() + first + 1 : 0);
        }
        else if (ins.arguments && (movie.classes[method_.klass].base == NativeShape ||
                                  movie.classes[method_.klass].base == NativeFont ||
                                  movie.classes[method_.klass].base == NativeProxy))
        {
            result = raise_error(script_.context, NativeArgumentError, "Native base takes no arguments",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (result == FVM_OK)
        {
            stack_.resize(first);
        }
        return result;
    }
    FVM_Value klass;
    const FVM_Result result = script_.new_class(ins.index, stack_.back(), outer_, outer_count_, scopes_.values(),
                                               available_, depth_ + 1, klass);
    if (result == FVM_OK)
    {
        stack_.set_back(klass);
    }
    return result;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Identify authored classes and manage their class and instance field storage.
 * RU: Определять авторские классы и хранить поля классов и экземпляров.
 */
#include "library_values.hpp"
#include "proxy.hpp"
#include "array_instance.hpp"
#include "amf_contracts.hpp"
#include "instance.hpp"
#include "instance_lineage.hpp"
#include "../core/property_key.hpp"
#include "class_layout.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "scalar_classes.hpp"
#include "script.hpp"
#include "../capi/table_index_binding.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{
const char InstanceKey[] = "__avm2_instance"; /* Managed slot table on private clip state. */


/* EN: Reserve the class object's identity key ahead of its field storage.
 * RU: Зарезервировать ключ идентичности класса перед хранилищем полей. */
size_t field_key(const FVM_Object *storage, size_t slot)
{
    return storage->resource_kind == FVM_RESOURCE_AVM2_CLASS ? FVM_AVM2_CLASS_FIELD_BASE + slot : slot;
}


/* EN: Resolve the index of the class in storage if it owns an isolation mask.
 * RU: Разрешить индекс класса в storage, если у него есть маска изоляции. */
size_t isolated_class(const FVM_AVM2Movie &movie, FVM_Object *storage)
{
    if (storage->resource_kind != FVM_RESOURCE_AVM2_CLASS)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const size_t index = class_index(movie, object(storage));
    if (index == FVM_AVM2_NO_CLASS || movie.classes[index].unshared_statics.empty())
    {
        return FVM_AVM2_NO_CLASS;
    }
    return index;
}
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
size_t class_index(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    FVM_Object *klass = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    if (!klass || klass->owner != movie.owner || klass->resource_kind != FVM_RESOURCE_AVM2_CLASS ||
        !klass->resource_result_valid || klass->resource_result.type != FVM_VALUE_OBJECT ||
        klass->resource_result.object != movie.resource)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const Slots::const_iterator index = klass->indexed.find(FVM_AVM2_CLASS_INDEX_SLOT);
    if (index == klass->indexed.end() || index->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const double n = index->second.number;
    if (!(n >= 0 && n < movie.classes.size()) || std::floor(n) != n)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const size_t slot = static_cast<size_t>(n);
    const Class &declared = movie.classes[slot];
    return !declared.scope.empty() && declared.scope.back().object == klass ? slot : FVM_AVM2_NO_CLASS;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
bool class_method_receiver(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver)
{
    const Method &method = movie.methods[index];
    const Class &klass = movie.classes[method.klass];
    if (klass.scope.empty() || index == klass.static_init || index == klass.instance_init ||
        method.outer_required > klass.scope.size())
    {
        return false;
    }
    return method.static_member ? class_index(movie, receiver) == method.klass :
        is_subclass(movie, instance(movie, receiver).index, method.klass);
}


/* EN: Get the stored authored instance or display sidecar.
 * RU: Получить хранилище авторского экземпляра или объекта сцены. */
static FVM_Object *authored_storage(FVM_Object *receiver)
{
    if (receiver->resource_kind == FVM_RESOURCE_ARRAY)
    {
        return array_instance_fields(receiver);
    }
    if (receiver->resource_kind == FVM_RESOURCE_AVM2_INSTANCE || receiver->resource_kind == FVM_RESOURCE_AVM2_FONT)
    {
        return receiver;
    }
    FVM_Object *data = 0, *storage = 0;
    return state(receiver, data) == FVM_OK && private_object(data, InstanceKey, storage) == FVM_OK ? storage : 0;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_AVM2Movie *instance_domain(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *storage = value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context ?
        authored_storage(value.object) : 0;
    FVM_Object *token = storage && storage->resource_result_valid && storage->resource_result.type == FVM_VALUE_OBJECT ?
        storage->resource_result.object : 0;
    return token && token->resource_kind == FVM_RESOURCE_AVM2_CLASS && token->resource_result_valid &&
        token->resource_result.type == FVM_VALUE_OBJECT ? fvm_avm2_domain_plan(token->resource_result.object) : 0;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
Instance instance(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    Instance result = {0, FVM_AVM2_NO_CLASS};
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != movie.owner)
    {
        return result;
    }
    return project_instance(movie, authored_storage(value.object));
}


/* EN: Match an instantiated native class, excluding interfaces from the prototype chain.
 * RU: Сопоставить экземпляр нативному классу без учёта интерфейсов в цепочке прототипов. */
static bool native_prototype(const FVM_AVM2Movie &movie, const FVM_Value &value, GlobalNative id)
{
    Type type = core_class_type(id);
    if (type == AnyType)
    {
        type = extension_class_type(id);
    }
    return type != AnyType && type != DataInputType && type != DataOutputType && type != BitmapDrawableType &&
        type != EventDispatcherInterfaceType && type != IDynamicPropertyOutputType &&
        type != IDynamicPropertyWriterType && type != IExternalizableType && type != IntType && type != UIntType && matches_type(movie, value, type, FVM_AVM2_NO_CLASS);
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result prototype_membership(const FVM_AVM2Movie &movie, const FVM_Value &value, const FVM_Value &constructor,
                                 FVM_ExecutionWorkScope &work, bool &matches)
{
    FVM_Context *context = movie.owner;
    FVM_Object *right = constructor.type == FVM_VALUE_OBJECT ? constructor.object : 0;
    if (!right || right->owner != context)
    {
        return raise_error(context, NativeTypeError, "Right operand of instanceof must be a class or function",
                           FVM_AVM2_INSTANCEOF_ERROR);
    }
    const FVM_AVM2Movie *domain = right->resource_kind == FVM_RESOURCE_AVM2_CLASS &&
        right->resource_result.type == FVM_VALUE_OBJECT ? fvm_avm2_domain_plan(right->resource_result.object) : 0;
    const size_t klass = domain ? class_index(*domain, constructor) : FVM_AVM2_NO_CLASS;
    GlobalNative native = builtin_class_id(context, constructor);
    const bool function = right->resource_kind == FVM_RESOURCE_AVM2_FUNCTION;
    if (native == NoNative && klass == FVM_AVM2_NO_CLASS && !function)
    {
        native = installed_extension_class(context, right);
    }
    if (native == NoNative && klass == FVM_AVM2_NO_CLASS && !function)
    {
        return raise_error(context, NativeTypeError, "Right operand of instanceof must be a class or function",
                           FVM_AVM2_INSTANCEOF_ERROR);
    }
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Cannot access an undefined object",
                           FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
    }
    if (klass != FVM_AVM2_NO_CLASS)
    {
        matches = !domain->classes[klass].interface_type && is_subclass(*domain, instance(*domain, value).index, klass);
        return FVM_OK;
    }
    if (native != NoNative)
    {
        matches = native_prototype(movie, value, native);
        return FVM_OK;
    }
    const Properties::const_iterator prototype = right->properties.find("prototype");
    matches = false;
    if (prototype == right->properties.end() || prototype->second.type != FVM_VALUE_OBJECT ||
        value.type != FVM_VALUE_OBJECT || !value.object)
    {
        return FVM_OK;
    }
    return has_native_prototype(*value.object, prototype->second.object, work, matches);
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result has_native_prototype(FVM_Object &value, const FVM_Object *prototype,
                                FVM_ExecutionWorkScope &work, bool &matches)
{
    matches = false;
    FVM_Object *node = value.prototype;
    for (unsigned int depth = 0; node && depth < FVM_PROTOTYPE_MAX_DEPTH; ++depth, node = node->prototype)
    {
        if (node == prototype)
        {
            matches = true;
            return FVM_OK;
        }
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return node ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result read_dynamic(FVM_Object *storage, const FVM_Value &name, FVM_Value &out)
{
    fvm_detail::string key;
    const FVM_Result status = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (status != FVM_OK)
    {
        return status;
    }
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator member = storage->properties.find(key);
    if (member == storage->properties.end())
    {
        if (storage->resource_kind == FVM_RESOURCE_AVM2_INSTANCE && storage->accessors.find(key) != storage->accessors.end())
        {
            return fvm_object_get_bytes(storage->owner, storage, key.data(), key.size(), &out);
        }
        fvm_value_undefined(&out);
        return FVM_NOT_FOUND;
    }
    out = member->second;
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result write_dynamic(FVM_Context *context, FVM_Object *storage, const FVM_Value &name, const FVM_Value &value)
{
    fvm_detail::string key;
    FVM_Result status = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (status == FVM_OK && storage->resource_kind == FVM_RESOURCE_AVM2_INSTANCE &&
        storage->accessors.find(key) != storage->accessors.end())
    {
        return fvm_object_set_bytes(context, storage, key.data(), key.size(), &value);
    }
    FVM_Value retained = value;
    if (status == FVM_OK)
    {
        status = fvm_native_result(context, FVM_OK, &retained);
    }
    if (status == FVM_OK)
    {
        storage->properties[key] = retained;
    }
    return status;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result delete_dynamic(FVM_Object *storage, const FVM_Value &name)
{
    fvm_detail::string key;
    const FVM_Result status = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (status == FVM_OK)
    {
        storage->properties.erase(key);
        if (storage->resource_kind == FVM_RESOURCE_AVM2_INSTANCE)
        {
            storage->accessors.erase(key);
        }
        storage->attributes.erase(key);
    }
    return status;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
bool display_node(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    FVM_Object *data = 0, *library = 0;
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == movie.owner &&
        state(value.object, data) == FVM_OK && private_object(data, "library", library) == FVM_OK &&
        (library == movie.library || (movie.resource && fvm_avm2_bound_domain(data) == movie.resource));
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *receiver, size_t index, FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0, *storage = receiver;
    const Class &klass = movie.classes[index];
    const bool ordinary = ordinary_base(klass.base);
    if (klass.scope.empty())
    {
        return FVM_ERROR;
    }
    if (klass.base == NativeArray)
    {
        if (receiver->resource_kind != FVM_RESOURCE_ARRAY || receiver->resource || receiver->release_resource)
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_object_create(movie.owner, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (ordinary)
    {
        if (receiver->resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
        {
            return FVM_ERROR;
        }
        receiver->resource_kind = FVM_RESOURCE_AVM2_INSTANCE;
    }
    else if (klass.base == NativeFont)
    {
        if (receiver->resource_kind != FVM_RESOURCE_AVM2_FONT)
        {
            return FVM_ERROR;
        }
    }
    else
    {
        if (state(receiver, data) != FVM_OK || data->properties.find(InstanceKey) != data->properties.end())
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_object_create(movie.owner, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope retained(movie.owner, storage);
    storage->resource_result = klass.scope.back();
    storage->resource_result_valid = true;
    const FVM_Result result = initialize_instance_lineage(movie, index, *storage, work);
    if (result != FVM_OK)
    {
        return result;
    }
    if (klass.base == NativeArray)
    {
        receiver->resource = storage;
    }
    else if (data)
    {
        data->properties[InstanceKey] = object(storage);
    }
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result initialize_fields(const FVM_AVM2Movie &movie, FVM_Object *storage, const MemberLayout &layout,
                             FVM_ExecutionWorkScope &work)
{
    for (size_t i = layout.first_field; i < layout.first_field + layout.field_count; ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Slot &field = movie.fields[i].slot;
        if (field.initialized)
        {
            FVM_Value value = field.initial;
            result = field.namespace_initial ? namespace_constant(movie.owner, value) : FVM_OK;
            if (result == FVM_OK)
            {
                result = fvm_native_result(movie.owner, coerce_linked(movie, value, field.type, field.value_class), &value);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            storage->indexed[field_key(storage, i)] = value;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result allocate_class(FVM_AVM2Movie &movie, size_t index, size_t count, size_t available, FVM_Object *&out)
{
    Class &klass = movie.classes[index];
    const size_t scope_bytes = count * sizeof(FVM_Value);
    if (movie.state_bytes > available || scope_bytes > available - movie.state_bytes ||
        klass.statics.field_count > (available - movie.state_bytes - scope_bytes) / sizeof(Slots::entry))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_object_create(movie.owner, &out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(movie.owner, out);
    out->resource_kind = FVM_RESOURCE_AVM2_CLASS;
    out->resource_result = object(movie.resource);
    out->resource_result_valid = true;
    out->indexed[FVM_AVM2_CLASS_INDEX_SLOT] = number(static_cast<double>(index));
    klass.scope.resize(count);
    klass.scope.back() = object(out);
    movie.state_bytes += scope_bytes + klass.statics.field_count * sizeof(Slots::entry);
    return FVM_OK;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
const FVM_Value *stored_field(const FVM_Object *storage, size_t slot)
{
    const Slots::const_iterator match = storage->indexed.find(field_key(storage, slot));
    return match == storage->indexed.end() ? 0 : &match->second;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result capture_field(const FVM_AVM2Movie &movie, FVM_Object &storage, size_t slot, FVM_Value &out)
{
    const Slot &field = movie.fields[slot].slot;
    if (field.constant || field.type != AnyType)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t index = isolated_class(movie, &storage);
    if (index != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = movie.classes[index];
        if (klass.unshared_statics[slot - klass.statics.first_field])
        {
            return FVM_UNSUPPORTED;
        }
    }
    FVM_ObjectRootScope retained(storage.owner, &storage);
    FVM_Value ref;
    const FVM_Result result = fvm_capture_index_ref(storage.owner, &storage, field_key(&storage, slot), &ref);
    if (result == FVM_OK)
    {
        if (!stored_field(&storage, slot))
        {
            restore_field(&storage, slot, field.initial);
        }
        out = ref;
    }
    return result;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
void restore_field(FVM_Object *storage, size_t slot, const FVM_Value &value)
{
    storage->indexed[field_key(storage, slot)] = value;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result read_field(const FVM_AVM2Movie &movie, FVM_Object *storage, size_t slot, FVM_Value &out)
{
    const size_t index = isolated_class(movie, storage);
    if (index != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = movie.classes[index];
        if (klass.unshared_statics[slot - klass.statics.first_field])
        {
            return FVM_UNSUPPORTED;
        }
    }
    const FVM_Value *value = stored_field(storage, slot);
    if (value)
    {
        return fvm_table_read_entry(movie.owner, storage, *value, &out);
    }
    out = movie.fields[slot].slot.initial;
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result set_field(Script &script, FVM_Object *storage, size_t slot, const FVM_Value &value, bool init)
{
    FVM_AVM2Movie &movie = script.movie;
    const Slot &field = movie.fields[slot].slot;
    const size_t key = field_key(storage, slot);
    if (field.constant && (!init || storage->indexed.find(key) != storage->indexed.end()))
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = coerce_slot(script, field, converted);
    if (result == FVM_OK)
    {
        const FVM_Value *current = stored_field(storage, slot);
        FVM_Object *holder = current ? fvm_table_index_binding(*current) : 0;
        if (holder)
        {
            FVM_ObjectRootScope retain(script.context, holder);
            return fvm_object_set(script.context, holder, FVM_TABLE_INDEX_VALUE, &converted);
        }
        storage->indexed[key] = converted;
        const size_t index = isolated_class(movie, storage);
        if (index != FVM_AVM2_NO_CLASS)
        {
            Class &klass = movie.classes[index];
            klass.unshared_statics[slot - klass.statics.first_field] = 0;
        }
    }
    return result;
}
}

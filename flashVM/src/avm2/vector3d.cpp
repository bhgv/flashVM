/* Copyright (c) 2026 bhgv
 * EN: Execute Player 10 Vector3D members in the shared AVM2 activation.
 * RU: Исполнять члены Vector3D из Player 10 в общей активации AVM2.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "vector3d.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/standard.h"
#include <limits>

namespace fvm_avm2
{
namespace
{


/* EN: Map a public component to its private coordinate and basis constant.
 * RU: Связать открытую компоненту с закрытой координатой и константой базиса. */
struct Field
{
    const char *name;             /* Public coordinate name. */
    const char *axis;             /* Class constant or null for w. */
    double Vector3DData::*member; /* Corresponding numeric field. */
};

const Field Fields[] = {{"x", "X_AXIS", &Vector3DData::x}, {"y", "Y_AXIS", &Vector3DData::y},
    {"z", "Z_AXIS", &Vector3DData::z}, {"w", 0, &Vector3DData::w}}; /* Constructor and slot order. */
const size_t FieldCount = sizeof(Fields) / sizeof(*Fields); /* Coordinates accepted by the constructor. */
const unsigned long FirstAxisSlot = 1; /* Class token slot zero stores its identity. */
const Vector3DData Origin = {0, 0, 0, 0}; /* Default constructor values. */


/* EN: Describe the arguments accepted by one class or instance method.
 * RU: Описать допустимые аргументы метода класса или экземпляра. */
struct Signature
{
    const char *name; /* Public AS3 identifier. */
    bool is_static;   /* True for a class method. */
    size_t minimum;   /* Required argument count. */
    size_t maximum;   /* Maximum argument count and formal length. */
};

const Signature Methods[] = {
    {"distance", true, 2, 2}, {"angleBetween", true, 2, 2},
    {"clone", false, 0, 0}, {"toString", false, 0, 0}, {"negate", false, 0, 0},
    {"normalize", false, 0, 0}, {"project", false, 0, 0}, {"scaleBy", false, 1, 1},
    {"add", false, 1, 1}, {"subtract", false, 1, 1}, {"dotProduct", false, 1, 1},
    {"crossProduct", false, 1, 1}, {"incrementBy", false, 1, 1}, {"decrementBy", false, 1, 1},
    {"equals", false, 1, 2}, {"nearEquals", false, 2, 3}
}; /* Flash Player 10 method set. */


/* EN: Match an exact coordinate or basis name, using FieldCount for a missing field.
 * RU: Найти координату или ось по точному имени, вернуть FieldCount при отсутствии. */
size_t field_index(const FVM_Value &key, bool is_static)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        const char *name = is_static ? Fields[i].axis : Fields[i].name;
        if (name && core_name(key, name))
        {
            return i;
        }
    }
    return FieldCount;
}


/* EN: Resolve a signature only on its declaring receiver.
 * RU: Разрешать сигнатуру только на соответствующем получателе. */
const Signature *signature(const FVM_Value &key, bool is_static)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (Methods[i].is_static == is_static && core_name(key, Methods[i].name))
        {
            return Methods + i;
        }
    }
    return 0;
}


/* EN: Publish a complete set of numeric components.
 * RU: Сохранить полный набор числовых компонент. */
void assign(FVM_Object &vector, const Vector3DData &data)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        fvm_value_number(&vector.indexed[static_cast<unsigned long>(i)], data.*Fields[i].member);
    }
}


/* EN: Distinguish a missing object from a failed Vector3D coercion.
 * RU: Отличать отсутствующий объект от ошибки приведения к Vector3D. */
FVM_Result argument_error(FVM_Context *context, const FVM_Value &value)
{
    const bool empty = value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
    return raise_error(context, NativeTypeError, "Expected a Vector3D",
        empty ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_COERCION_ERROR);
}


/* EN: Use the VM's Number spelling and omit w from the public string.
 * RU: Применить запись Number из ВМ и опустить w в открытой строке. */
FVM_Result describe(FVM_Context *context, const Vector3DData &data, FVM_Value &out)
{
    const char prefix[] = "Vector3D(";
    fvm_detail::vector<char> bytes;
    for (size_t i = 0; i + 1 < sizeof(prefix); ++i)
    {
        bytes.push_back(prefix[i]);
    }
    for (size_t i = 0; i < FieldCount && Fields[i].axis; ++i)
    {
        if (i)
        {
            bytes.push_back(',');
            bytes.push_back(' ');
        }
        const FVM_Value component = fvm_movieclip_storage::number(data.*Fields[i].member);
        FVM_Value text;
        const FVM_Result status = fvm_value_to_string(context, &component, &text);
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t size = fvm_value_string_size(&text);
        for (size_t j = 0; j < size; ++j)
        {
            bytes.push_back(text.string[j]);
        }
    }
    bytes.push_back(')');
    FVM_Value borrowed;
    const FVM_Result status = fvm_value_string_bytes(&borrowed, bytes.begin(), bytes.size());
    return status == FVM_OK ? fvm_value_to_string(context, &borrowed, &out) : status;
}
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Object *vector3d_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *v = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return v && v->owner == context && v->resource_kind == FVM_RESOURCE_AVM2_VECTOR3D ? v : 0;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
Vector3DData vector3d_snapshot(const FVM_Object &vector)
{
    Vector3DData data;
    for (size_t i = 0; i < FieldCount; ++i)
    {
        const fvm_movieclip_storage::Slots::const_iterator slot = vector.indexed.find(static_cast<unsigned long>(i));
        data.*Fields[i].member = slot != vector.indexed.end() && slot->second.type == FVM_VALUE_NUMBER ?
            slot->second.number : std::numeric_limits<double>::quiet_NaN();
    }
    return data;
}


/* [GC:] EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result new_vector3d_value(FVM_Context *context, const Vector3DData &data, FVM_Value &out)
{
    FVM_Object *v = 0;
    const FVM_Result status = fvm_object_create(context, &v);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope root(context, v);
        v->resource_kind = FVM_RESOURCE_AVM2_VECTOR3D;
        assign(*v, data);
        out = fvm_movieclip_storage::object(v);
    }
    return status;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result read_vector3d(const FVM_Object &vector, const FVM_Value &key, FVM_Value &out)
{
    const size_t index = field_index(key, false);
    const bool length = core_name(key, "length");
    if (index == FieldCount && !length && !core_name(key, "lengthSquared"))
    {
        return FVM_NOT_FOUND;
    }
    const Vector3DData data = vector3d_snapshot(vector);
    fvm_value_number(&out, index < FieldCount ? data.*Fields[index].member : length ? data.length() : data.dot(data));
    return FVM_OK;
}


/* [GC:] EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result read_vector3d_axis(FVM_Object &token, const FVM_Value &key, FVM_Value &out)
{
    const size_t index = field_index(key, true);
    if (index == FieldCount)
    {
        return FVM_NOT_FOUND;
    }
    const unsigned long slot = FirstAxisSlot + static_cast<unsigned long>(index);
    const fvm_movieclip_storage::Slots::const_iterator stored = token.indexed.find(slot);
    if (stored != token.indexed.end() && vector3d_value(token.owner, stored->second))
    {
        out = stored->second;
        return FVM_OK;
    }
    Vector3DData axis = Origin;
    axis.*Fields[index].member = 1;
    const FVM_Result status = new_vector3d_value(token.owner, axis, out);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope root(token.owner, out.object);
        token.indexed[slot] = out;
    }
    return status;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
bool vector3d_member(const FVM_Value &key, bool is_static)
{
    return core_name(key, "length") || (!is_static && core_name(key, "lengthSquared")) ||
        field_index(key, is_static) < FieldCount || signature(key, is_static);
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
size_t vector3d_arity(const FVM_Value &key, bool is_static)
{
    const Signature *method = signature(key, is_static);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result Vector3DOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > FieldCount)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Vector3D arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    Vector3DData data = Origin;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value value = args[i];
        const FVM_Result status = frame_.coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        data.*Fields[i].member = value.number;
    }
    return new_vector3d_value(context, data, out);
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result Vector3DOperation::write(FVM_Object &vector, const FVM_Value &key, const FVM_Value &value)
{
    const size_t index = field_index(key, false);
    if (index == FieldCount)
    {
        return raise_error(vector.owner, NativeReferenceError, "Cannot write Vector3D property",
            vector3d_member(key, false) ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    FVM_Value number = value;
    const FVM_Result result = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
    if (result == FVM_OK)
    {
        vector.indexed[static_cast<unsigned long>(index)] = number;
    }
    return result;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result Vector3DOperation::method(FVM_Object *vector, const FVM_Value &key, size_t count,
                                     const FVM_Value *args, FVM_Value &out)
{
    const Signature *method = signature(key, !vector);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = frame_.script_.context;
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Vector3D arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    const bool scale = core_name(key, "scaleBy");
    const bool approximate = core_name(key, "nearEquals");
    const FVM_Object *first = vector ? vector : vector3d_value(context, args[0]);
    if (!first)
    {
        return argument_error(context, args[0]);
    }
    const FVM_Object *second = 0;
    if (count && !scale)
    {
        const FVM_Value &other = args[vector ? 0 : 1];
        second = vector3d_value(context, other);
        if (!second)
        {
            return argument_error(context, other);
        }
    }
    double scalar = 0;
    if (scale || approximate)
    {
        FVM_Value value = args[scale ? 0 : 1];
        const FVM_Result status = frame_.coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        scalar = value.number;
    }
    Vector3DData a = vector3d_snapshot(*first);
    const Vector3DData b = second ? vector3d_snapshot(*second) : Origin;
    if (!vector)
    {
        fvm_value_number(&out, core_name(key, "distance") ? a.subtract(b).length() : a.angle(b));
        return FVM_OK;
    }
    if (core_name(key, "toString"))
    {
        return describe(context, a, out);
    }
    bool all = false;
    if ((approximate || core_name(key, "equals")) && count == method->maximum)
    {
        FVM_Value flag = args[count - 1];
        const FVM_Result status = coerce(context, flag, BooleanType);
        if (status != FVM_OK)
        {
            return status;
        }
        all = flag.boolean != 0;
    }
    const Vector3DResult result = vector3d_evaluate(key, a, b, scalar, all, out);
    if (result == Vector3DFresh)
    {
        return new_vector3d_value(context, a, out);
    }
    if (result == Vector3DUpdate)
    {
        assign(*vector, a);
    }
    return FVM_OK;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
FVM_Result vector3d_signature(const FVM_Value &key, size_t count)
{
    const Signature *method = signature(key, false);
    if (!method || core_name(key, "toString"))
    {
        return FVM_NOT_FOUND;
    }
    return count < method->minimum || count > method->maximum ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN/RU: See vector3d.hpp. / См. vector3d.hpp. */
Vector3DResult vector3d_evaluate(const FVM_Value &key, Vector3DData &a, const Vector3DData &b,
    double scalar, bool all, FVM_Value &out)
{
    const bool approximate = core_name(key, "nearEquals");
    const bool scale = core_name(key, "scaleBy");
    if (core_name(key, "dotProduct"))
    {
        fvm_value_number(&out, a.dot(b));
        return Vector3DScalar;
    }
    if (approximate || core_name(key, "equals"))
    {
        fvm_value_boolean(&out, approximate ? a.near_equals(b, scalar, all) : a.equals(b, all));
        return Vector3DScalar;
    }
    if (core_name(key, "clone"))
    {
        return Vector3DFresh;
    }
    if (core_name(key, "crossProduct"))
    {
        a = a.cross(b);
        return Vector3DFresh;
    }
    if (core_name(key, "add") || core_name(key, "subtract"))
    {
        a = core_name(key, "add") ? a.add(b) : a.subtract(b);
        return Vector3DFresh;
    }
    fvm_value_undefined(&out);
    if (core_name(key, "normalize"))
    {
        fvm_value_number(&out, a.normalize());
    }
    else if (core_name(key, "project"))
    {
        a.project();
    }
    else if (scale || core_name(key, "negate"))
    {
        a.scale(scale ? scalar : -1);
    }
    else
    {
        const double w = a.w;
        a = core_name(key, "incrementBy") ? a.add(b) : a.subtract(b);
        a.w = w;
    }
    return Vector3DUpdate;
}
}

/* Copyright (c) 2026 bhgv
 * EN: Map exact built-in Vector type parameters to native specialization IDs.
 * RU: Сопоставлять точные параметры Vector нативным идентификаторам.
 */
#include "vector_types.hpp"

namespace fvm_avm2
{


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
GlobalNative vector_class(GlobalNative element, bool wildcard)
{
    if (wildcard)
    {
        return NativeVectorAny;
    }
    switch (element)
    {
    case NativeInt: return NativeVectorInt;
    case NativeUInt: return NativeVectorUInt;
    case NativeNumber: return NativeVectorNumber;
    case NativeObject: return NativeVectorObject;
    case NativeVector3D: return NativeVectorSpatial;
    default: return NoNative;
    }
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
Type vector_type(GlobalNative id)
{
    switch (id)
    {
    case NativeVectorInt: return VectorIntType;
    case NativeVectorUInt: return VectorUIntType;
    case NativeVectorNumber: return VectorNumberType;
    case NativeVectorAny: return VectorAnyType;
    case NativeVectorObject: return VectorObjectType;
    case NativeVectorSpatial: return VectorSpatialType;
    default: return AnyType;
    }
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
Type vector_element_type(Type vector)
{
    switch (vector)
    {
    case VectorIntType: return IntType;
    case VectorUIntType: return UIntType;
    case VectorNumberType: return NumberType;
    case VectorObjectType: return ObjectType;
    case VectorSpatialType: return Vector3DType;
    default: return AnyType;
    }
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
bool vector_class_id(GlobalNative id)
{
    return id == NativeVector || vector_type(id) != AnyType;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
void bind_vector_names(Names &names)
{
    for (size_t i = 1; i < names.values.size(); ++i)
    {
        Name &name = names.values[i];
        if (!name.generic_base)
        {
            continue;
        }
        const Name &base = names.values[name.generic_base];
        const Name &element = names.values[name.generic_argument];
        if (base.native != NativeVector || !base.qualified || base.xml_attribute ||
            (name.generic_argument && (!element.qualified || !element.builtin_type || element.generic_base)))
        {
            continue;
        }
        const GlobalNative id = vector_class(element.native, !name.generic_argument);
        if (id != NoNative)
        {
            name.native = id;
            name.type = vector_type(id);
            name.builtin_type = true;
        }
    }
}
}

/* Copyright (c) 2026 bhgv
 * EN: Built-in Vector specialization identities and static ABC binding.
 * RU: Идентификаторы специализаций Vector и статическое связывание ABC.
 */
#ifndef FVM_AVM2_VECTOR_TYPES_HPP
#define FVM_AVM2_VECTOR_TYPES_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Return a supported Vector class for the element type token, or NoNative.
 * RU: Вернуть поддерживаемый класс Vector для маркера типа или NoNative. */
GlobalNative vector_class(GlobalNative element, bool wildcard);


/* EN: Return the exact instance type, or AnyType for other class IDs.
 * RU: Вернуть точный тип экземпляра или AnyType для прочих классов. */
Type vector_type(GlobalNative id);


/* EN: Return the canonical class token for a concrete Vector instance.
 * RU: Вернуть канонический маркер класса экземпляра Vector. */
GlobalNative vector_class_for_type(Type type);


/* EN: Return the qualified name of a specialization or null for other IDs.
 * RU: Вернуть полное имя специализации или нулевой указатель для прочих классов. */
const char *vector_class_name(GlobalNative id);


/* EN: Return the element coercion type for a supported specialization.
 * RU: Вернуть тип приведения элемента поддерживаемой специализации. */
Type vector_element_type(Type vector);


/* EN: Keep the two specialization families independent of other geometry types.
 * RU: Сохранять независимость двух семейств специализаций от типов геометрии. */
inline bool nested_vector_type(Type type)
{
    return (type >= VectorNestedIntType && type <= VectorNestedSpatialType) ||
        type == VectorNestedStringType;
}


/* EN: Recognize both sets of concrete Vector instances.
 * RU: Распознать обе группы конкретных экземпляров Vector. */
inline bool graphics_vector_type(Type type)
{
    return (type >= VectorGraphicsDataType && type <= VectorGraphicsFillType) ||
        type == VectorGraphicsStrokeType;
}

inline bool vector_instance_type(Type type)
{
    return (type >= VectorIntType && type <= VectorSpatialType) || nested_vector_type(type) ||
        graphics_vector_type(type) || type == VectorContentElementType || type == VectorTabStopType ||
        type == VectorStringType || type == VectorBitmapDataType || type == VectorStageVideoType || type == VectorStage3DType || type == VectorStandardWorkerType;
}


/* EN: Test whether packed slots for type are initialized to null.
 * RU: Проверить, инициализируются ли плотные ячейки типа type значением null. */
inline bool vector_reference_elements(Type type)
{
    return type == VectorAnyType || type == VectorObjectType || type == VectorSpatialType ||
        nested_vector_type(type) || graphics_vector_type(type) || type == VectorContentElementType ||
        type == VectorTabStopType || type == VectorStringType || type == VectorBitmapDataType || type == VectorStageVideoType || type == VectorStage3DType || type == VectorStandardWorkerType;
}


/* EN: Classify supported TypeNames after graph validation and version gating.
 * RU: Распознать поддерживаемые TypeName после проверки графа и версии. */
void bind_vector_names(Names &names);


/* EN: Recognize the Vector factory or a supported specialized class.
 * RU: Распознать фабрику Vector либо поддерживаемую специализацию. */
bool vector_class_id(GlobalNative id);
}
#endif

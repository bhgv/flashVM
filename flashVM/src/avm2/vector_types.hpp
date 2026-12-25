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


/* EN: Return the element coercion type for a supported specialization.
 * RU: Вернуть тип приведения элемента поддерживаемой специализации. */
Type vector_element_type(Type vector);


/* EN: Test whether packed slots for type are initialized to null.
 * RU: Проверить, инициализируются ли плотные ячейки типа type значением null. */
inline bool vector_reference_elements(Type type)
{
    return type == VectorAnyType || type == VectorObjectType || type == VectorSpatialType;
}


/* EN: Classify supported TypeNames after graph validation and version gating.
 * RU: Распознать поддерживаемые TypeName после проверки графа и версии. */
void bind_vector_names(Names &names);


/* EN: Recognize the Vector factory or a supported specialized class.
 * RU: Распознать фабрику Vector либо поддерживаемую специализацию. */
bool vector_class_id(GlobalNative id);
}
#endif

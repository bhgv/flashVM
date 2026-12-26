/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed content elements for the Flash Text Engine.
 * RU: Управляемые элементы содержимого Flash Text Engine.
 */
#ifndef FVM_AVM2_CONTENT_ELEMENT_HPP
#define FVM_AVM2_CONTENT_ELEMENT_HPP
#include "library_values.hpp"

namespace fvm_avm2
{
/* EN: Recognize the abstract base and admitted concrete classes.
 * RU: Распознать абстрактную базу и допущенные конкретные классы. */
bool content_element_class(GlobalNative id);


/* EN: Identify a fixed member on a concrete content element.
 * RU: Определить фиксированный член конкретного элемента содержимого. */
bool content_element_property(GlobalNative id, const FVM_Value &name);


/* [GC:] EN: Borrow a rooted receiver and read its field, or NOT_FOUND.
 * RU: Заимствовать удерживаемый объект и прочитать поле либо вернуть NOT_FOUND. */
FVM_Result read_content_element(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce the rooted input, validate it and then update the field.
 * RU: Привести удерживаемый ввод, проверить и лишь затем обновить поле. */
FVM_Result write_content_element(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value);


/* EN: Discover the declared method arity, or the no-method sentinel.
 * RU: Определить объявленную арность либо признак отсутствующего метода. */
size_t content_element_arity(GlobalNative id, const FVM_Value &name);


/* EN: Recognize the fixed class marker used for inline graphics.
 * RU: Распознать фиксированный маркер класса для встроенной графики. */
bool content_element_constant(GlobalNative id, const FVM_Value &name);
}
#endif

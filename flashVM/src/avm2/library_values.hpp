/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private managed slots of the native standard-library values.
 * RU: Закрытые управляемые поля нативных значений стандартной библиотеки.
 */
#ifndef FVM_AVM2_LIBRARY_VALUES_HPP
#define FVM_AVM2_LIBRARY_VALUES_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
enum LibrarySlot
{
    LibraryId,     /* Exact GlobalNative tag. */
    LibraryFirst,  /* First class-specific value. */
    LibrarySecond, /* Second class-specific value. */
    LibraryThird,  /* Third class-specific value. */
    LibraryFourth, /* Fourth class-specific value. */
    LibraryFifth   /* Fifth class-specific value. */
};

/* [GC:] EN: Allocate an empty value of id and publish it for the caller to root.
 * RU: Выделить пустое значение id и вернуть его для удержания вызывающим. */
FVM_Result new_library_value(FVM_Context *context, GlobalNative id, FVM_Value &out);

/* [GC:] EN: Materialize a public Namespace from a borrowed constant-pool URI.
 * RU: Создать управляемый Namespace из заимствованного URI пула констант. */
FVM_Result namespace_constant(FVM_Context *context, FVM_Value &value);


/* EN: Access a current application-domain facade without adding an ownership cycle in C++.
 * RU: Получить представление текущего домена приложений через управляемые ссылки. */
FVM_Result application_domain(FVM_Object &domain, FVM_Value &out);
FVM_Result security_domain(FVM_Context *context, FVM_Value &out);
FVM_Result parent_application_domain(FVM_Object &child, FVM_Object &origin);
FVM_Result read_parent_domain(FVM_Object &scope, FVM_Value &out);


/* [GC:] EN: Bind the fresh facade target to this imported movie before its first frame.
 * An already populated facade cannot accept a second plan in this profile.
 * RU: Связать свободный объект домена target с загруженным фильмом до первого кадра.
 * Текущий профиль поддерживает один план на объект домена. */
FVM_Result bind_application_domain(FVM_Object &domain, FVM_Object &target);
}
#endif

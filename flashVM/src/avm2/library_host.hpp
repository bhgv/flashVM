/* Copyright (c) 2026 bhgv
 * EN: Native properties and actions of Player 9 host library classes.
 * RU: Нативные свойства и действия системных классов библиотеки Player 9.
 */
#ifndef FVM_AVM2_LIBRARY_HOST_HPP
#define FVM_AVM2_LIBRARY_HOST_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Read a host property and recognize supported static methods.
 * RU: Прочитать системное свойство и распознать поддерживаемый статический метод. */
FVM_Result read_host_member(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce and publish the verified Multitouch.inputMode request.
 * RU: Преобразовать и опубликовать проверенный запрос Multitouch.inputMode. */
FVM_Result write_multitouch_mode(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Borrow System.ime after a script has requested it.
 * RU: Заимствовать System.ime после первого обращения из сценария. */
FVM_Object *ime_dispatcher(FVM_Context *context);


/* [GC:] EN: Read Player 9 capabilities or encode their live values as a server query.
 * RU: Прочитать возможности Player 9 или собрать запрос из текущих значений. */
FVM_Result read_capabilities(FVM_Context *, const FVM_Value &, FVM_Value &);
size_t host_method_arity(GlobalNative id, const FVM_Value &name);
}
#endif

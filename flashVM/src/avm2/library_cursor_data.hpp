/* Copyright (c) 2026 bhgv
 * [GC:] EN: MouseCursorData fields and register/unregister routed to the shared C API.
 * RU: Поля MouseCursorData и регистрация/удаление через общий C API.
 */
#ifndef FVM_AVM2_LIBRARY_CURSOR_DATA_HPP
#define FVM_AVM2_LIBRARY_CURSOR_DATA_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Construct a managed descriptor with no retained OS resources.
 * RU: Создать управляемый дескриптор без ресурсов ОС. */
FVM_Result construct_cursor_data(FVM_Context *, size_t count, FVM_Value &out);

/* EN: Read/write exact managed property types on a rooted descriptor.
 * RU: Чтение/запись точных типов управляемых полей удерживаемого дескриптора. */
FVM_Result read_cursor_data(FVM_Object &, const FVM_Value &name, FVM_Value &out);
FVM_Result write_cursor_data(FVM_Object &, const FVM_Value &name, const FVM_Value &value);

/* EN: Recognize and call the two FP10.2 methods.
 * RU: Распознать и вызвать два метода FP10.2. */
size_t cursor_registration_arity(const FVM_Value &name);
FVM_Result call_cursor_registration(FVM_Context *, const FVM_Value &name, size_t count,
                                    const FVM_Value *args, FVM_Value &out);
}
#endif

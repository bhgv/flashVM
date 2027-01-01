/* Copyright (c) 2027 bhgv
 * [GC:] EN: Callback-local access to native BitmapData members.
 * RU: Доступ из обработчика к встроенным членам BitmapData.
 */
#ifndef FVM_FRE_BITMAP_MEMBERS_HPP
#define FVM_FRE_BITMAP_MEMBERS_HPP
#include "fre_frame.hpp"

namespace fvm_fre
{


/* [GC:] EN: Resolve name on rooted bitmap value. On read return its scalar
 * in out. Reject write requests and shadowed names without side effects.
 * RU: Разрешить name на удерживаемом bitmap value. При чтении записать
 * скаляр в out. Отклонить запись и затенённые имена без побочных эффектов. */
FREResult bitmap_property(const FVM_Value &value, const char *name, bool write, FVM_Value &out);


/* [GC:] EN: Return independent local bitmap bounds in out or check a
 * write attempt with null out. Only original read-only accessors qualify.
 * RU: Выдать независимые границы локального растра в out или проверить
 * попытку записи при нулевом out. Нужен исходный геттер только для чтения. */
FREResult bitmap_rect(Frame &frame, const FVM_Value &value, FREObject *out);


/* [GC:] EN: Invoke one checked native bitmap method on the rooted value.
 * Borrow argc tokens in argv from frame. Optional out receives an unsigned
 * Number, a rooted copy or null. Failure preserves pixels and out. Owner thread only.
 * RU: Вызвать проверенную функцию растра на удерживаемом value. Заимствовать
 * argc токенов argv из frame. Необязательный out получает беззнаковый Number
 * либо копию с корнем или null. При отказе пиксели и out неизменны. Только поток владельца. */
FREResult bitmap_method(Frame &frame, const FVM_Value &value, const char *name,
    uint32_t argc, FREObject argv[], FREObject *out);
}
#endif

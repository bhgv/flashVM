/* Copyright (c) 2026 bhgv
 * EN: Expose typed options of the existing NetConnection and NetStream services.
 * RU: Предоставить типизированные параметры действующих NetConnection и NetStream.
 */
#ifndef FVM_AVM2_LIBRARY_NET_OPTIONS_HPP
#define FVM_AVM2_LIBRARY_NET_OPTIONS_HPP /* Private AS3 network option bridge. */
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Copy the owner default into a newly constructed AS3 connection.
 * RU: Скопировать настройку владельца в новое соединение AS3. */
void initialize_net_encoding(FVM_Object &receiver);


/* [GC:] EN: Read an option on the rooted receiver or class, returning NOT_FOUND
 * for other members. Report a script error for options that require a connection.
 * RU: Прочитать параметр удерживаемого объекта или класса. Для остальных членов
 * вернуть NOT_FOUND. Параметры активного соединения проверяют его состояние. */
FVM_Result read_net_option(FVM_Object &receiver, GlobalNative id, GlobalNative klass,
                           const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce and validate a write on the rooted receiver. No socket I/O.
 * RU: Преобразовать и проверить запись на удерживаемом объекте. Без сетевого ввода-вывода. */
FVM_Result write_net_option(FVM_Object &receiver, GlobalNative id, const FVM_Value &name,
                            const FVM_Value &value);


/* [GC:] EN: Handle a typed NetStream receive method on the rooted receiver.
 * RU: Выполнить типизированный метод приёма NetStream для удерживаемого объекта. */
FVM_Result call_net_receive(FVM_Object &receiver, const FVM_Value &name, const FVM_Value *args, FVM_Value &out);
}
#endif

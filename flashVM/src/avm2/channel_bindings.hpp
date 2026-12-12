/* Copyright (c) 2026 bhgv
 * EN: Identify native channels and approved AS3 channel methods.
 * RU: Распознавать нативные каналы и доступные AS3 методы каналов.
 */
#ifndef FVM_AVM2_CHANNEL_BINDINGS_HPP
#define FVM_AVM2_CHANNEL_BINDINGS_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Check a native channel handle, including one whose enrollment closed.
 * RU: Распознать нативный канал, включая канал с закрытым подключением. */
bool is_channel(FVM_Context *context, FVM_Object *object);


/* EN: Match an allowed channel method and return its declared arity.
 * RU: Вернуть объявленное число параметров доступного метода канала. */
size_t channel_method_arity(const FVM_Value &name);
}
#endif

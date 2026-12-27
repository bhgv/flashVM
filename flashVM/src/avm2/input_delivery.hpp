/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared scene input helpers for pointer, keyboard, touch and gestures.
 * RU: Общие помощники ввода сцены для мыши, клавиатуры, касаний и жестов.
 */
#ifndef FVM_AVM2_INPUT_DELIVERY_HPP
#define FVM_AVM2_INPUT_DELIVERY_HPP
#include "input_events.hpp"
#include "events.hpp"
#include "loader_state.hpp"
#include "../core/runtime.hpp"

namespace fvm_avm2
{
/* EN: Snapshot ordinary keyboard modifiers. / RU: Снимок обычных модификаторов. */
void input_event_modifiers(FVM_Object &event, const FVM_KeyboardState &keys);

/* [GC:] EN: Find or materialize the active stage; caller roots the result.
 * RU: Найти или создать активную сцену; вызывающий удерживает результат. */
FVM_Result find_input_stage(FVM_Context *context, FVM_Object *&stage);

/* [GC:] EN: Capture the ancestor path and materialize an event when needed.
 * RU: Снять путь предков и создать событие при наличии слушателей. */
FVM_Result prepare_input_event(FVM_Object &target, LoaderEvent id, fvm_detail::vector<FVM_Value> &path,
                   FVM_ExecutionWorkScope &work, FVM_Object *&event, unsigned int flags = FVM_AVM2_EVENT_BUBBLES);
}
#endif

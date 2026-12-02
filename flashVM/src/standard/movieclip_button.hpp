/* Copyright (c) 2026 bhgv
 * EN: Native button states and owner-thread event delivery.
 * RU: Состояния авторских кнопок и доставка событий в потоке владельца.
 */
#ifndef FVM_MOVIECLIP_BUTTON_HPP
#define FVM_MOVIECLIP_BUTTON_HPP /* Guard button integration with scene and input. */
#include "../core/execution_work_scope.hpp"


/* [GC:] EN: Retain the immutable definition and start the instance in Up.
 * RU: Удержать неизменяемое описание и начать в состоянии Up. */
void fvm_movieclip_init_button(FVM_Object *clip, FVM_Object *state, FVM_Object *definition);


/* EN: Identify an authored button without ActionScript property lookup.
 * RU: Определить авторскую кнопку без запроса свойств ActionScript. */
bool fvm_movieclip_is_button(FVM_Object *clip);


/* [GC:] EN: Test the independent HitTest state at the host's world point.
 * RU: Проверить отдельное состояние HitTest в мировой точке указателя. */
FVM_Result fvm_movieclip_button_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &hit);


/* [GC:] EN: Apply a visual transition and deliver matching SWF actions and script methods.
 * RU: Применить переход состояния, доставить действия SWF и методы ActionScript. */
FVM_Result fvm_movieclip_button_transition(FVM_Context *context, FVM_Object *clip, unsigned event,
    unsigned frame, const char *method, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver authored button KeyPress records in source order.
 * RU: Доставить записи KeyPress кнопки в исходном порядке. */
FVM_Result fvm_movieclip_button_key(FVM_Context *context, FVM_Object *clip, unsigned key,
    FVM_ExecutionWorkScope &work);
#endif

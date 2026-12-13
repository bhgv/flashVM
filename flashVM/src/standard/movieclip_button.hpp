/* Copyright (c) 2026 bhgv
 * EN: Native button states and owner-thread event delivery.
 * RU: Состояния авторских кнопок и доставка событий в потоке владельца.
 */
#ifndef FVM_MOVIECLIP_BUTTON_HPP
#define FVM_MOVIECLIP_BUTTON_HPP /* Guard button integration with scene and input. */
#include "../core/execution_work_scope.hpp"

#define FVM_BUTTON_CLASS_VERSION 0x0080U /* Hide the Button class before SWF6. */


/* [GC:] EN: Stage the Button class and its prototype from retained Object and display bindings.
 * RU: Подготовить Button и его прототип из сохранённых Object и свойств сцены. */
FVM_Result fvm_button_stage(FVM_Context *, fvm_detail::map<fvm_detail::string, FVM_Value> &);


/* [GC:] EN: Link a newly authored SWF6+ button to its own prototype.
 * RU: Связать созданную кнопку SWF6+ с её отдельным прототипом. */
void fvm_button_set_prototype(FVM_Object *clip);


/* EN: Identify the constructor in a portable graph. / RU: Определить конструктор при переносе графа. */
unsigned long fvm_button_callback_id(FVM_NativeFunction);


/* EN: Restore the constructor from its ID. / RU: Восстановить конструктор по ID. */
FVM_NativeFunction fvm_button_callback_from_id(unsigned long);

/* [GC:] EN: Retain the immutable definition and start the instance in Up.
 * RU: Удержать неизменяемое описание и начать в состоянии Up. */
void fvm_movieclip_init_button(FVM_Object *clip, FVM_Object *state, FVM_Object *definition);


/* EN: Identify an authored button without ActionScript property lookup.
 * RU: Определить авторскую кнопку без запроса свойств ActionScript. */
bool fvm_movieclip_is_button(FVM_Object *clip);


/* EN: Identify a button from an AVM2 timeline, including loaded SWF content.
 * RU: Определить кнопку шкалы AVM2, включая загруженный SWF. */
bool fvm_movieclip_is_as3_button(FVM_Object *clip);


/* [GC:] EN: Ensure the rooted AS3 button's state objects are available.
 * RU: Подготовить объекты состояний удерживаемой кнопки AS3. */
FVM_Result fvm_movieclip_prepare_button_states(FVM_Object &clip);


/* [GC:] EN: Project an authored visual frame without entering its timeline or
 * triggering sound. The caller retains clip.
 * RU: Показать видимый кадр удерживаемой авторской кнопки без входа
 * в кадр таймлайна и без запуска звука. */
FVM_Result fvm_movieclip_project_button(FVM_Object &clip, unsigned int frame);


/* [GC:] EN: Select a native visual state and deliver sound for a supplied transition.
 * A zero sound selector requests only the frame change.
 * RU: Выбрать нативное состояние и доставить звук указанного перехода.
 * Нулевой селектор запрашивает только смену кадра. */
FVM_Result fvm_movieclip_button_frame(FVM_Context *context, FVM_Object *clip, unsigned frame, unsigned sound = 0);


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

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind typed AS3 input data to the existing host input and event APIs.
 * RU: Связать типизированные данные ввода AS3 с вводом хоста и доставкой событий.
 */
#ifndef FVM_AVM2_INPUT_EVENTS_HPP
#define FVM_AVM2_INPUT_EVENTS_HPP
#include "names.hpp"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include "flashvm/touch.h"
#include "flashvm/gesture_event.h"

class FVM_ExecutionWorkScope; /* Shared budget between host input and guest callbacks. */

namespace fvm_avm2
{


/* EN: Return the maximum constructor arity of a native Event class.
 * RU: Вернуть максимальное число аргументов конструктора нативного класса Event. */
size_t input_event_arity(GlobalNative id);


/* EN: True for the native base or concrete FP10.1 gesture event class.
 * RU: Истина для базового или конкретного нативного класса жестов FP10.1. */
inline bool gesture_event_class(GlobalNative id)
{
    return id == NativeGestureEvent || id == NativeTransformGestureEvent || id == NativePressAndTapGestureEvent;
}


/* EN: Find the type and mutability of the public field name on input event class id.
 * RU: Получить тип и доступность записи для открытого поля name события ввода id. */
Type input_event_field_type(GlobalNative id, const FVM_Value &name, bool &writable);


/* [GC:] EN: Write constructor fields from borrowed args into rooted event.
 * Base Event needs no extra fields. Conversion errors leave the event unpublished.
 * RU: Записать поля конструктора из заимствованных args в удерживаемый event.
 * Для Event дополнительных полей нет. При ошибке событие не публикуется. */
FVM_Result init_input_event(FVM_Object &event, GlobalNative id, size_t count, const FVM_Value *args);


/* EN: Read a subclass field from a retained event, or return NOT_FOUND for other members.
 * RU: Прочитать поле подкласса удерживаемого события или вернуть NOT_FOUND для других полей. */
FVM_Result read_input_event(FVM_Object &event, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Update a writable input field using its native scalar or object type.
 * RU: Записать доступное поле ввода с его нативным типом числа или объекта. */
FVM_Result write_input_event(FVM_Object &event, const FVM_Value &name, const FVM_Value &value);


/* [GC:] EN: Deliver a primary transition at the published native stage point.
 * wheel selects wheel delivery with delta. Work includes hit picking and guest calls.
 * RU: Доставить действие основной кнопки в опубликованной точке сцены.
 * wheel выбирает прокрутку с delta. Work учитывает выбор цели и вызовы гостя. */
FVM_Result mouse_stage_event(FVM_Context *context, FVM_MouseEventType type, double x, double y, bool wheel, double delta,
                             FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver an explicit sample using the existing scene path and work budget.
 * RU: Доставить явный отсчёт, используя существующий путь сцены и бюджет. */
FVM_Result touch_stage_event(FVM_Context *context, FVM_TouchPhase phase, const FVM_TouchSample &sample,
                             FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver a recognized gesture and provide a detached capability snapshot.
 * RU: Доставить распознанный жест и предоставить независимый снимок возможностей. */
FVM_Result gesture_stage_event(FVM_Context *context, const FVM_GestureEventSample &sample,
                               FVM_ExecutionWorkScope &work);
FVM_Result gesture_capability_vector(FVM_Context *context, unsigned long mask, FVM_Value &out);


/* [GC:] EN: Locate and root one AVM2 target for a secondary click without touching the primary gesture.
 * RU: Найти и удержать цель AVM2 для правого щелчка, сохранив основной жест. */
FVM_Result secondary_stage_click(FVM_Context *context, double x, double y, FVM_ExecutionWorkScope &work);

/* EN/RU: Independent middle button, no primary focus/click / Отдельная средняя кнопка. */
FVM_Result middle_stage_pointer(FVM_Context *context, bool down, double x, double y, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Notify the active Stage of an opted-in native window close.
 * RU: Уведомить активную Stage о запросе закрытия нативного окна. */
FVM_Result window_stage_close(FVM_Context *context, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Retire any pressed target and emit a nonbubbling cancel to the active Stage.
 * RU: Освободить цель нажатия и послать активной Stage невсплывающую отмену. */
FVM_Result cancel_primary_pointer(FVM_Context *context, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver a key transition using the previously published state for release detection.
 * The owner thread has already published the new key state when handlers run.
 * RU: Доставить изменение клавиши, взяв прежнее состояние для определения отпускания.
 * Обработчики потока владельца видят уже опубликованное новое состояние. */
FVM_Result keyboard_stage_event(FVM_Context *context, const FVM_KeyboardState &previous, bool pressed,
                                 FVM_ExecutionWorkScope &work);


/* [GC:] EN: Notify a published focus transition from previous to next. Both may be null.
 * The owner thread retains both endpoints and supplies work, available bytes and next call depth.
 * Host calls use a zero depth and let the event entry allocate its own frame.
 * RU: Доставить опубликованный переход фокуса previous → next. Допускаются null.
 * Поток владельца удерживает обе цели, передаёт бюджет работы, байты и глубину вызова.
 * При вызове из хоста глубина равна нулю, доставщик выделяет отдельный кадр. */
FVM_Result focus_stage_event(FVM_Context *context, FVM_Object *previous, FVM_Object *next,
                              FVM_ExecutionWorkScope &work, size_t available = 0, unsigned int depth = 0);


/* [GC:] EN: Ask the old target or Stage to allow Tab to select next, even when next is already focused.
 * A cancelled event, nested change or detached next leaves allowed false.
 * RU: Запросить у прежней цели или Stage выбор next по Tab, в том числе при сохранении фокуса.
 * Отмена, вложенная смена или отсоединение next сбрасывают allowed. */
FVM_Result allow_tab_focus(FVM_Context *context, FVM_Object *previous, FVM_Object *next,
                           FVM_ExecutionWorkScope &work, bool &allowed);


/* [GC:] EN: Release pointer identities that left Stage. Keep the physical button state.
 * RU: Освободить цели указателя, покинувшие Stage. Сохранить состояние кнопки. */
void discard_detached_pointer(FVM_Context *context);
}
#endif

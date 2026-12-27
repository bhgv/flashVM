/* Copyright (c) 2026 bhgv
 * EN: Share the private typed input event layout between producers and property access.
 * RU: Общая раскладка типизированных событий для создания и чтения свойств.
 */
#ifndef FVM_AVM2_INPUT_EVENT_FIELDS_HPP
#define FVM_AVM2_INPUT_EVENT_FIELDS_HPP
#include "loader_state.hpp"

namespace fvm_avm2
{


/* EN: Index nonoverlapping fields shared by the two input subclasses.
 * RU: Пронумеровать непересекающиеся поля двух подклассов ввода. */
enum InputSlot
{
    InputLocalX = EventInput, /* Pixel coordinate relative to the recipient. */
    InputLocalY,    /* Pixel coordinate relative to the recipient. */
    InputRelated,   /* Retained other endpoint of a hover transition. */
    InputCtrl,      /* Control modifier. */
    InputAlt,       /* Alt modifier. */
    InputShift,     /* Shift modifier. */
    InputButton,    /* Primary button state. */
    InputDelta,     /* Signed wheel line delta. */
    InputStageX,    /* Native stage X snapshot, or absent for script input. */
    InputStageY,    /* Native stage Y snapshot, or absent for script input. */
    InputChar,      /* Host-provided character code. */
    InputKey,       /* Host virtual key code. */
    InputLocation,  /* Standard, left, right or numpad location. */
    InputTouchId = EventInput + 64, /* EN: Separate from legacy payload slots. RU: Отдельно от прежних полей. */
    InputPrimary,   /* EN: Primary contact flag. RU: Признак основного контакта. */
    InputSizeX, InputSizeY, InputPressure, /* EN: Sensor values. RU: Данные датчика. */
    InputCommand, InputControl, /* EN: Optional AIR modifiers. RU: Модификаторы AIR. */
    InputRelatedInaccessible, /* EN: Event data only. RU: Только данные события. */
    InputGesturePhase, /* EN: Nullable progress name. RU: Имя фазы или null. */
    InputScaleX,    /* EN: Horizontal scale. RU: Масштаб по X. */
    InputScaleY,    /* EN: Vertical scale. RU: Масштаб по Y. */
    InputRotation,  /* EN: Rotation in degrees. RU: Угол в градусах. */
    InputOffsetX,   /* EN: Horizontal offset. RU: Смещение по X. */
    InputOffsetY,   /* EN: Vertical offset. RU: Смещение по Y. */
    InputTapLocalX, /* EN: Second local X. RU: Локальный X второй точки. */
    InputTapLocalY, /* EN: Second local Y. RU: Локальный Y второй точки. */
    InputTapStageX, InputTapStageY /* EN: Second native point snapshot. RU: Снимок второй точки. */
};
}
#endif

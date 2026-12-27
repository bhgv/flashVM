# Player 10.1 · События жестов, созданные скриптом (R09)

[English](AVM2_GESTURE_EVENTS.md) · [Multitouch](AVM2_MULTITOUCH.ru.md) ·
[TouchEvent](AVM2_TOUCH_EVENT.ru.md) ·
[Урок AS3](../examples/actionscript/swf10_gesture_events/README.ru.md)

До загрузки SWF 10 выберите профиль FP10.1. Единый нативный диспетчер
событий принимает GestureEvent, TransformGestureEvent и
PressAndTapGestureEvent. Два конкретных подкласса наследуют GestureEvent,
а он — Event. GesturePhase предоставляет ALL, BEGIN, UPDATE и END:
строки all, begin, update и end.

| Класс | Собственные данные и константы |
| --- | --- |
| GestureEvent | phase (String или null), localX/localY, stageX/stageY (вычисляемые, только чтение), модификаторы; GESTURE_TWO_FINGER_TAP |
| TransformGestureEvent | scaleX/scaleY, rotation, offsetX/offsetY; GESTURE_PAN, GESTURE_ROTATE, GESTURE_SWIPE, GESTURE_ZOOM |
| PressAndTapGestureEvent | tapLocalX/tapLocalY, tapStageX/tapStageY (вычисляемые, только чтение); GESTURE_PRESS_AND_TAP |

Скалярные поля (кроме координат сцены) доступны для записи. Начальные
числа координат, угла и смещения равны нулю, масштаб — единице.
Поля событий хранятся в тех же управляемых слотах и обслуживаются
общим диспетчером C++98, как MouseEvent и TouchEvent. Копии сохраняют
данные, но не прежнюю цель и состояние доставки. updateAfterEvent
использует прежний запрос перерисовки. При доставке скриптового события
объекту сцены обе локальные точки преобразуются его мировой матрицей.
Обе VM используют одинаковые проверенные операции событий; отдельной
реализации JIT не требуется.

```actionscript
import flash.events.GesturePhase;
import flash.events.TransformGestureEvent;

var event:TransformGestureEvent = new TransformGestureEvent(
    TransformGestureEvent.GESTURE_PAN, true, false,
    GesturePhase.UPDATE, 10, 20, 1, 1, 0, 5, -2);
dispatchEvent(event);
```

Эта часть предоставляет данные событий скрипта. Она не заявляет
аппаратную поддержку жестов в Multitouch, не открывает устройства,
не синтезирует жесты и не меняет прежний распознаватель C. Явная доставка
касаний остаётся в существующих C API; доставка жестов хоста — отдельный
шаг. Более поздние AIR velocity и directional tap отложены до их этапа.
Диагностическая строка toString читаема, а не воспроизводит исторические
ошибки формата подклассов. Физические устройства, точные координаты
при 3D и платформенная маршрутизация остаются открытыми.

Справка: [GestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/GestureEvent.html),
[TransformGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TransformGestureEvent.html),
[PressAndTapGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/PressAndTapGestureEvent.html).

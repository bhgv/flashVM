# События жестов Player 10.1 (R09)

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
| GestureEvent | phase (String или null), localX/localY, stageX/stageY (снимок или вычисляемые, только чтение), модификаторы; GESTURE_TWO_FINGER_TAP |
| TransformGestureEvent | scaleX/scaleY, rotation, offsetX/offsetY; GESTURE_PAN, GESTURE_ROTATE, GESTURE_SWIPE, GESTURE_ZOOM |
| PressAndTapGestureEvent | tapLocalX/tapLocalY, tapStageX/tapStageY (снимок или вычисляемые, только чтение); GESTURE_PRESS_AND_TAP |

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

## Доставка хостом

Переносимый C89 интерфейс [gesture_event.h](../include/flashvm/gesture_event.h) доставляет уже распознанные события. Устройства не открываются и не определяются; хост передаёт вид, фазу и точку сцены. VM проецирует точку (и вторую точку press-and-tap) в выбранную цель, сохраняет снимок исходных координат сцены и использует существующий удерживаемый путь предков. Запись local или tap-local сбрасывает соответствующий снимок. Клоны не удерживают снимок доставки.

- [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.ru.md) доставляет синхронно.
- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.ru.md) копирует запись в общую ограниченную FIFO касаний/клавиш/мыши/прежних жестов.
- [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.ru.md) и [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.ru.md) задают и читают возможности независимо для каждого контекста.

Фазой управляет хост. Swipe и двухпальцевый tap требуют ALL; смещения swipe — нормализованные направления -1/0/1, не расстояние. Для pan backend передаёт значения смещения AS3, zoom — коэффициенты масштабирования, rotate — угол в градусах. Остальные поля остаются нейтральными. Явная доставка не зависит от Multitouch.inputMode и заявленной маски; автоматическую маршрутизацию выбирает backend. Доставка и декларация не синтезируют мышь.

[Пример жестов хоста](../examples/actionscript/swf10_host_gestures/README.ru.md) проверяет нативную доставку, преобразованные координаты, стабильные снимки, FIFO-копии, независимые векторы возможностей и нативный JIT. Аппаратное распознавание и платформенные маршруты — отдельная работа; прежний C распознаватель мыши не меняется.

Более поздние AIR velocity и directional tap отложены до их этапа.
Диагностическая строка toString читаема, а не воспроизводит исторические
ошибки формата подклассов. Физические устройства, точные координаты
при 3D и платформенная маршрутизация остаются открытыми.

Справка: [GestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/GestureEvent.html),
[TransformGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TransformGestureEvent.html),
[PressAndTapGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/PressAndTapGestureEvent.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
<!-- source-links:end -->

# Player 10.1 Multitouch и возможности ввода хоста (R09)

[English](AVM2_MULTITOUCH.md) · [Профили API](AVM2_API_PROFILE.ru.md) ·
[TouchEvent](AVM2_TOUCH_EVENT.ru.md) · [FIFO](INPUT_QUEUE.md) ·
[Урок AS3](../examples/actionscript/swf10_multitouch/README.ru.md) ·
[Урок C90](../examples/embedding/touch_input/README.ru.md)

## Интерфейс ActionScript

До загрузки SWF 10 выберите FP10.1. Два нативных класса содержат
только статические члены: `flash.ui.Multitouch` и
`flash.ui.MultitouchInputMode`. В прежних профилях и SWF 9 имена
недоступны, включая рефлексию.

| Свойство | Значение |
| --- | --- |
| maxTouchPoints | Число одновременных контактов по данным хоста; изначально 0 |
| supportsTouchEvents | True при положительном заявленном числе |
| supportsGestureEvents | True при ненулевой заявленной маске жестов |
| supportedGestures | Новый фиксированный Vector.<String> заявленных имён событий или null при нулевой маске |
| inputMode | Строка для чтения/записи: gesture (по умолчанию), touchPoint или none |

Константы GESTURE, TOUCH_POINT и NONE принадлежат MultitouchInputMode.
Некорректная строка режима вызывает ArgumentError #2008, прежнее значение
сохранено. Свойства возможностей доступны только для чтения.

```actionscript
import flash.ui.Multitouch;
import flash.ui.MultitouchInputMode;

if (Multitouch.supportsTouchEvents)
{
    Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
}
```

## Переносимый контракт хоста

Подключите [flashvm/touch.h](../include/flashvm/touch.h).

| C API | Аргументы и результат |
| --- | --- |
| [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.ru.md) | context, unsigned long count (0..2147483647) |
| [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.ru.md) | context, unsigned long *count |
| [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.ru.md) | context, [FVM_MultitouchMode](../include/flashvm/touch.h#L55) |
| [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.ru.md) | context, [FVM_MultitouchMode](../include/flashvm/touch.h#L55) *mode |

Все четыре функции возвращают [FVM_Result](../include/flashvm/flashvm.h#L42) и работают в потоке владельца
VM. Ошибочный контекст, указатель результата, число или режим приводят
к [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); при ошибке записи прежнее значение не меняется.
Каждый контекст начинается с числа 0 и GESTURE, независимо от остальных.
Рабочая VM не создаёт фиктивных аппаратных возможностей. C и AS3
читают и записывают единое значение режима, включая настоящий JIT.

```c
FVM_MultitouchMode requested;
FVM_Result status;

status = fvm_input_set_max_touch_points(context, 2);
if (status == FVM_OK)
{
    status = fvm_input_get_multitouch_mode(context, &requested);
}
/* Последующие события ОС преобразует адаптер с учётом requested. */
```

Число — декларация, а не опрос датчика или предел таблицы контактов.
Явные [`fvm_input_dispatch_touch`](../include/flashvm/touch.h#L48) и [`fvm_input_enqueue_touch`](../include/flashvm/input_queue.h#L56) — это
низкоуровневая доставка, намеренно независимая от запрошенного режима
и заявленного числа. Встраивающий backend учитывает запрос при переводе
событий устройства. Автоматическая маршрутизация, синтез жестов/мыши,
обнаружение физического устройства пока не заявлены.
Правила доступа, файловые и сетевые политики не меняются.

Тесты ASC из исходников проверяют статические и динамические имена,
два живых контекста с разными декларациями, некорректный режим, запись
свойства только для чтения, GC, отказ SWF 9, интерпретатор и нативный JIT.

Справка: [Flash Platform Multitouch](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/Multitouch.html)
и [MultitouchInputMode](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/MultitouchInputMode.html).

Используйте [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.ru.md) и [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.ru.md) для заявления шести видов жестов независимо от числа касаний. Начальная маска ноль. Возвращаемый Vector — независимый снимок в фиксированном порядке: pan, rotate, zoom, swipe, двухпальцевый tap, press-and-tap. См. [события жестов](AVM2_GESTURE_EVENTS.ru.md) и [пример](../examples/actionscript/swf10_host_gestures/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:56](../include/flashvm/input_queue.h#L56) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MultitouchMode` | enum | [include/flashvm/touch.h:55](../include/flashvm/touch.h#L55) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

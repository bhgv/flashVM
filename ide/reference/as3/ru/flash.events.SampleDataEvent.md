# flash.events.SampleDataEvent

[English](../en/flash.events.SampleDataEvent.md)

Доступен с SWF 10. Event с позицией аудиоотсчёта и необязательным ByteArray. FlashVM поддерживает объект события и обычную доставку EventDispatcher; автоматическую генерацию отсчётов Sound и аудиовызов этот класс не реализует.

## Конструктор

```actionscript
new SampleDataEvent(type:String, bubbles:Boolean = false,
                    cancelable:Boolean = false, position:Number = 0,
                    data:ByteArray = null)
```

- type обычно равен [SAMPLE_DATA](flash.events.SampleDataEvent.SAMPLE_DATA.md).
- bubbles и cancelable управляют существующими правилами распространения Event.
- position — позиция аудиоотсчёта, а не байтовый курсор переданного буфера.
- data — управляемая ссылка; допускается null.

## Члены

- [position](flash.events.SampleDataEvent.position.md) — изменяемая позиция отсчёта.
- [data](flash.events.SampleDataEvent.data.md) — изменяемый управляемый буфер.
- [clone](flash.events.SampleDataEvent.clone.md) — независимое событие с общим буфером.
- [toString](flash.events.SampleDataEvent.toString.md) — строка полей события.

## Пример

```actionscript
import flash.events.SampleDataEvent;
import flash.utils.ByteArray;

var bytes:ByteArray = new ByteArray();
bytes.writeFloat(0.25);
var event:SampleDataEvent = new SampleDataEvent(
    SampleDataEvent.SAMPLE_DATA, false, false, 128, bytes);
var copy:SampleDataEvent = event.clone() as SampleDataEvent;
trace(copy.data === bytes); // true
```

[Подробный API](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md) · [Запускаемый урок](../../../../flashVM/examples/actionscript/swf10_sample_data_event/README.ru.md)

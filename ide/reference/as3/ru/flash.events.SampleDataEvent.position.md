# flash.events.SampleDataEvent.position

[English](../en/flash.events.SampleDataEvent.position.md) · [SampleDataEvent](flash.events.SampleDataEvent.md)

`position:Number` — свойство для чтения и записи, по умолчанию ноль. Описывает позицию аудиоотсчёта независимо от байтового курсора ByteArray.position. Изменение позиции одного события не меняет числовое поле его клона.

```actionscript
import flash.events.SampleDataEvent;
var event:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA);
event.position = 128;
trace(event.position); // 128
```

[Подробный API](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md)

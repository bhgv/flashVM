# flash.events.SampleDataEvent.data

[English](../en/flash.events.SampleDataEvent.data.md) · [SampleDataEvent](flash.events.SampleDataEvent.md)

`data:ByteArray` — свойство для чтения и записи, по умолчанию null. Событие удерживает управляемую ссылку, clone делит её с исходным событием. Изменение буфера или его курсора видно обоим событиям; присваивание другого буфера одному событию не заменяет ссылку другого. До чтения проверяйте null и доступные байты.

```actionscript
import flash.events.SampleDataEvent;
import flash.utils.ByteArray;
var event:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA);
event.data = new ByteArray();
event.data.writeFloat(0.25);
event.data.position = 0;
trace(event.data.readFloat()); // 0.25
```

[Подробный API](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md)

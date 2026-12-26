# flash.events.SampleDataEvent.position

[Русский](../ru/flash.events.SampleDataEvent.position.md) · [SampleDataEvent](flash.events.SampleDataEvent.md)

`position:Number` is read/write and defaults to zero. It describes the audio sample offset, independent of the ByteArray.position byte cursor. Changing the position of one event leaves its clone's numeric field unchanged.

```actionscript
import flash.events.SampleDataEvent;
var event:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA);
event.position = 128;
trace(event.position); // 128
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md)

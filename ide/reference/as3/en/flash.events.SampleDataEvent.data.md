# flash.events.SampleDataEvent.data

[Русский](../ru/flash.events.SampleDataEvent.data.md) · [SampleDataEvent](flash.events.SampleDataEvent.md)

`data:ByteArray` is read/write and defaults to null. The event retains the managed reference, and clone shares it. Mutating the buffer or advancing its cursor is visible through both event objects; assigning a different buffer to one does not replace the other event's reference. Check for null and available bytes before reading.

```actionscript
import flash.events.SampleDataEvent;
import flash.utils.ByteArray;
var event:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA);
event.data = new ByteArray();
event.data.writeFloat(0.25);
event.data.position = 0;
trace(event.data.readFloat()); // 0.25
```

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md)

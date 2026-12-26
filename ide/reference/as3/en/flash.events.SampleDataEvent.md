# flash.events.SampleDataEvent

[Русский](../ru/flash.events.SampleDataEvent.md)

Available from SWF 10. An Event carrying an audio sample offset and an optional ByteArray. FlashVM supports the event object and ordinary EventDispatcher delivery; Sound's automatic sample generation and the audio callback are not implemented by this class.

## Constructor

```actionscript
new SampleDataEvent(type:String, bubbles:Boolean = false,
                    cancelable:Boolean = false, position:Number = 0,
                    data:ByteArray = null)
```

- type is normally [SAMPLE_DATA](flash.events.SampleDataEvent.SAMPLE_DATA.md).
- bubbles and cancelable control the existing Event propagation rules.
- position is the audio sample offset, not the byte cursor of the supplied buffer.
- data is a managed reference; null is valid.

## Members

- [position](flash.events.SampleDataEvent.position.md) — mutable sample position.
- [data](flash.events.SampleDataEvent.data.md) — mutable managed buffer.
- [clone](flash.events.SampleDataEvent.clone.md) — independent event sharing the buffer.
- [toString](flash.events.SampleDataEvent.toString.md) — formatted event fields.

## Example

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

[Detailed API guide](../../../../flashVM/doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md) · [Runnable tutorial](../../../../flashVM/examples/actionscript/swf10_sample_data_event/README.md)

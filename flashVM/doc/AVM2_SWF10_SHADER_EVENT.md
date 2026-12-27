# flash.events.ShaderEvent (SWF 10)

[Русский](AVM2_SWF10_SHADER_EVENT.ru.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.md) · [Events](AVM2_SCENES_EVENTS.md) · [Runnable tutorial](../examples/actionscript/swf10_shader_event/README.md)

ShaderEvent is an Event subclass for describing shader completion and its managed result. It can be authored and dispatched to any compatible dispatcher, including ShaderJob. FlashVM uses the same native event payload descriptors, GC-traced indexed slots, event path and clone operation from interpreted and JIT-compiled ABC. All three result references may be provided by the caller; none is copied or disposed by the event.

## Reference

| Member | Contract |
| --- | --- |
| `new ShaderEvent(type:String, bubbles:Boolean=false, cancelable:Boolean=false, bitmap:BitmapData=null, array:ByteArray=null, vector:Vector.<Number>=null)` | Constructs an Event with a required type and three optional managed references. The object starts with no target. |
| `ShaderEvent.COMPLETE:String` | Read-only class constant, value `"complete"`. |
| `bitmapData:BitmapData` | Read/write raster reference; default null. Assignment does not alter pixel data or ownership. |
| `byteArray:ByteArray` | Read/write raw result reference; default null. The cursor and endian belong to the shared ByteArray. |
| `vector:Vector.<Number>` | Read/write numeric result reference; default null. Assignment requires this actual Vector type, not Array or Vector.<int>. |
| `clone():Event` | New ShaderEvent containing the same type, flags and three references. No old dispatch target or cancellation state. |
| `toString():String` | Formats the common fields followed by bitmapData, byteArray and vector. |

The default flags match Event. A dynamic assignment still obeys the declared reference type. The event keeps its current payloads alive through GC; the clone retains its independent references. Reassigning one event's field does not replace the clone's slot, but modifications to the shared referent are visible to both. Use normal EventDispatcher methods to add/remove listeners and dispatch the event. Delivery and listener code run on the owning VM thread.

## Availability and limits

The class is admitted only at SWF 10 or later; the [SWF 9 reflection test](../tests/fixtures/avm2/swf9_spatial_gate/ShaderEventGateMovie.as) expects ReferenceError #1065. The [source tutorial](../examples/actionscript/swf10_shader_event/ShaderEventMovie.as) checks actual type, default flags, reflection, cloning, typed assignment, dispatch with cancellation, and retention across an explicit host collection. The synchronous ShaderJob CPU service does not dispatch ShaderEvent automatically. Asynchronous ShaderJob execution, progress and cancellation of an active job still need a native job lifecycle; do not model those by synchronous completion or synthesized events.

[Native payload definitions](../src/avm2/payload_events.cpp) · [Formatter](../src/avm2/event_string.inc) · [Dispatcher](../src/avm2/events.cpp).

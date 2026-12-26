# flash.events.SampleDataEvent (SWF 10)

[Русский](AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md) · [Event model](AVM2_SCENES_EVENTS.md) · [Tutorial](../examples/actionscript/swf10_sample_data_event/README.md)

A typed event payload for dynamic audio data. The implementation uses the same native event constructor, managed slots, member dispatch and cloning as the existing Event subclasses. The object itself does not generate samples; [dynamic Sound](AVM2_SWF10_DYNAMIC_SOUND.md) uses it at owner safe points.

## API

| AS3 member | Meaning and contract |
|---|---|
| `new SampleDataEvent(type:String, bubbles:Boolean=false, cancelable:Boolean=false, position:Number=0, data:ByteArray=null)` | Constructs an Event with a sample offset and optional managed byte buffer. |
| `SAMPLE_DATA:String` | Read-only static event type `"sampleData"`. |
| `position:Number` | Read/write sample position. It is not the byte cursor. |
| `data:ByteArray` | Read/write managed reference; null is allowed. |
| `clone():Event` | New SampleDataEvent with the same base flags and values. The ByteArray is shared, not copied. |
| `toString():String` | Uses the event's type, bubbles, cancelable, eventPhase, position and data. |

The native class is admitted from SWF 10; SWF 9 callers cannot obtain it through reflection or static class references. Ordinary EventDispatcher delivery is synchronous and uses the existing Event target/currentTarget model. Replacing the data property does not modify a previously cloned event. Mutating a shared ByteArray, including its cursor, is visible to both events. The buffer belongs to the event's VM context and stays reachable through the existing managed indexed slots.

## Implementation and tests

- [Class registration](../src/avm2/builtin_names.cpp), [version admission](../src/avm2/builtin_version.hpp).
- [Typed payload slots, defaults, constants and member access](../src/avm2/payload_events.cpp), [generic constructor](../src/avm2/event_construction.cpp), [event formatting](../src/avm2/event_string.inc).
- [ByteArray implementation](../src/avm2/byte_array.cpp), [event tests](../tests/fixtures/avm2/swf10/SampleDataEventMovie.as), [historical admission test](../tests/fixtures/avm2/swf9_spatial_gate/SampleDataEventGateMovie.as), [GC retention test](../tests/fixtures/avm2/swf10/SampleDataEventGCMovie.as), [legacy payload regression](../tests/fixtures/avm2/swf9_spatial_gate/LegacyPayloadEventMovie.as).

The native descriptor is shared by interpreter and JIT; it introduces no new public C function or platform-specific code. This page describes the event object only. Dynamic Sound scheduling and generation are described [separately](AVM2_SWF10_DYNAMIC_SOUND.md); physical device I/O, microphone input and Speex remain separate tasks; see [R08](SWF13_3D_ROADMAP.md).

Related / См. также: [Sound.extract](AVM2_SWF10_SOUND_EXTRACT.md), which reads an already loaded source independently of automatic dynamic generation. / Чтение загруженного источника независимо от динамической генерации.

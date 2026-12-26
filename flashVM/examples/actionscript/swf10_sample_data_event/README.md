# AS3 tutorial: SampleDataEvent and shared ByteArray

[Русский](README.ru.md) · [Source](SampleDataEventTutorial.as) · [SampleDataEvent API](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md)

## Build and run

Use the player-images profile and the pinned ASC import declarations described by the [fixture runner](../../../tests/fixtures/avm2/swf10/run_asc_trace.py). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_sample_data_event/SampleDataEventTutorial.as
```

## Walkthrough

1. The document extends MovieClip. Calling super initializes the display object; stop prevents timeline repetition.
2. Allocate ByteArray, write the exactly representable float 0.25 and reset its byte position to zero. This is a synthetic value, not recorded or played audio.
3. Construct a SampleDataEvent with position 128 (an audio sample position), non-bubbling and non-cancelable flags, and the buffer. clone creates a different event, but retains the same ByteArray.
4. Register the typed receive handler on an independent EventDispatcher. dispatchEvent calls it synchronously. The handler reads one float, moving the shared buffer cursor four bytes. Remove the listener afterwards to release the subscription.
5. The clone's sample position remains 128; its ByteArray cursor is now four. Validate these lines against [the trace](SampleDataEventTutorial.trace.txt):

```text
alias true true
sample 128 0.25
cursor 128 4
```

Both interpreter and JIT should produce the same lines; a mismatch means the event object, aliasing or dispatch is incorrect. ByteArray is managed, so no manual free is needed. A null or truncated data buffer must not be read; in production check for null and available bytes before consuming a float.

## API references

- [SampleDataEvent](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md) — typed payload and clone.
- [EventDispatcher and Event](../../../doc/AVM2_SCENES_EVENTS.md) — listener lifecycle.
- [ByteArray implementation](../../../src/avm2/byte_array.cpp) — writeFloat, readFloat and position.

The example does not produce sound. A real Sound sample callback and audio device still require their own implementation.

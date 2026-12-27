# ShaderEvent: managed payload and EventDispatcher

[Русский](README.ru.md) · [Examples](../../README.md) · [ShaderEvent reference](../../../doc/AVM2_SWF10_SHADER_EVENT.md)

Use this example when a native or ActionScript component needs to describe shader completion without copying its result. It tests a real authored event; it does not simulate an asynchronous job.

## Build and run

From the repository root, build the existing AVM2 timeline test target and choose the pinned Ruffle import source checkout as in the [ShaderJob tutorial](../swf10_shader_job/README.md).

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 --ticks 2 flashVM/examples/actionscript/swf10_shader_event/ShaderEventMovie.as
```

The runner compiles the source in both ASC modes, wraps the ABC in a SWF, executes interpreted and native JIT code, and explicitly collects between the two frame ticks. Compare [the expected trace](ShaderEventMovie.trace.txt); JIT execution must have native entries without fallback.

## Follow the program

- [ShaderEventMovie.as](ShaderEventMovie.as) extends MovieClip to receive frame callbacks. It stores a cloned event and an independent ShaderJob dispatcher as its only lasting references.
- The constructor creates an empty ShaderEvent and checks its null payloads, common flags, COMPLETE constant and class identity. It creates a 1 × 1 opaque BitmapData, a ByteArray containing 0.75 with cursor reset, and a two-cell Vector.<Number>.
- The six-argument constructor retains all three objects. clone creates a new event sharing those objects, not a byte or pixel copy. A dynamic assignment of Vector.<int> fails with TypeError #1034; the original numeric vector remains.
- Clearing the source's slots leaves the clone's references alive. The constructor registers a typed completion listener on a ShaderJob and a frame listener on the document. No computation starts.
- The first frame increments the counter and returns. On the second frame, after host collection, the event still provides the original pixel, bytes and numbers. dispatchEvent invokes the listener on the job: target and currentTarget are the job. preventDefault cancels the authored event and dispatchEvent returns false.
- The callback removes both listeners and releases its stored references. The objects are then eligible for normal GC if no other owners exist.

Use the SWF 9 [version gate](../../../tests/fixtures/avm2/swf9_spatial_gate/ShaderEventGateMovie.as) to test missing definition behavior. Automatic ShaderJob completion delivery awaits an actual asynchronous service.

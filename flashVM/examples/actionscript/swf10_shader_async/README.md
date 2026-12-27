# Cooperative ShaderJob: owner slices and completion

[Русский](README.ru.md) · [ShaderJob reference](../../../doc/AVM2_SWF10_SHADER_JOB.md)
· [ShaderEvent reference](../../../doc/AVM2_SWF10_SHADER_EVENT.md)
· [Source movie](ShaderAsyncMovie.as)

## What it demonstrates

A constant float4 PBJ is constructed from readable records. The movie creates
two long vector jobs and a short ByteArray and BitmapData job. It cancels the
first vector job after a real slice, changes the second job's target before
completion, then restarts that receiver in its completion listener.

1. `start()` or `start(false)` admits the job and returns with progress zero.
2. On each owner poll or frame tick FlashVM executes at most 64 samples of
   one queued job, returning incomplete jobs to the end of the queue.
3. Application code sees partial progress but no partial target writes.
4. Completion publishes the original target first and sends one typed
   `ShaderEvent.COMPLETE`. Queued receivers and original targets survive host GC.
5. Cancellation removes a pending job without completing or writing it.

## API used

| API | Purpose |
| --- | --- |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) | Constructor, shader, target, width, progress, start, cancel |
| [ShaderEvent](../../../doc/AVM2_SWF10_SHADER_EVENT.md) | COMPLETE, bitmapData, byteArray, vector, event target |
| [EventDispatcher](../../../doc/AVM2_SCENES_EVENTS.md) | Register and remove listeners |
| [C range executor](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_RANGE.md) | Shared native sample traversal |
| [Owner timer poll](../../../doc/TIMERS.md) | Cooperatively advance the queue without a display tick |

## Run from sources

Build the timeline test runner with CMake 3.10 or earlier repository-supported
options. From the repository root, with the ASC tool checkout at $RUFFLE:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/workspace/vm/flashvm_tests_avm2_timeline \
    --ruffle "$RUFFLE" --swf-version 10 --ticks 10 \
    flashVM/examples/actionscript/swf10_shader_async/ShaderAsyncMovie.as
```

[Expected trace](ShaderAsyncMovie.trace.txt). Both ASC modes and the interpreter
and native JIT are tested; the runner explicitly collects between ticks.
This is cooperative CPU execution, not a GPU dispatch or independent worker.

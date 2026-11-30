# AVM1 automatic GC safe points

The AVM1 interpreter and JIT check automatic GC at rooted instruction
boundaries, once every 64 dispatched instructions including the first.
These checks capture a slice or apply a completed
[background collection](GC_BACKGROUND.md) when due.

Before the check, the interpreter has registered the operand stack, local
bindings and receiver (`this`) in its root chain. Collection is skipped while
native callbacks execute and when GC is suspended. The collector runs only
when the allocation threshold is reached. `full` performs a separate one-shot
collection and preserves the prior mode.

## Native integration

An object returned through the C API is not automatically pinned. Native
clients must pin it or place it in a temporary GC root scope if it must remain
alive across an AVM1 execution or collection. Pointers to reclaimed objects
must not be reused. Do not call the context concurrently from multiple threads.

## Test

`tests/gc_avm1_safe_point.c` allocates unreachable objects and runs AVM1 End
in interpreter and JIT modes. It checks that the first entry schedules the
trace, then drives safe points until background retirement frees the objects
and the global object remains.

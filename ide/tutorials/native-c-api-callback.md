# fvm_stack_register_cfunction

[Русский](native-c-api-callback.ru.md)

Install or replace a named Lua-style C callback in a FlashVM context. The registration operation returns a status. The registered callback returns a count or a negative error.

```c
#include "flashvm/auxlib.h"

typedef int (*FVM_CFunction)(FVM_Stack *s);
FVM_Result fvm_stack_register_cfunction(FVM_Context *context,
    const char *name, FVM_CFunction callback, FVM_Object *capture);
```

Link with `flashvm`. Available in the public C API without a graphics backend or the Lua runtime. Synchronous, on the context owner thread. No flags, timeout or cancellation parameter.

![One registered function can produce undefined, the top value or a negative status.](images/native-c-api-callback.svg)

## Parameters and lifetime

**context** — live target context. Registrations are local to it. Native FVM_NativeFunction and script functions take precedence over a same-named stack registration during normal named dispatch.

**name** — nonempty NUL-terminated property name. The VM stores the key. Use `fvm_stack_register_cfunction_bytes(context, name, size, callback, capture)` to supply an explicit byte count, excluding any terminator.

**callback** — valid C function address. Keep its code loaded through the last invocation and while registered. It borrows the temporary argument stack for this call only. Do not retain the pointer or jump across VM frames with longjmp.

**capture** — NULL or an object from context. The registration keeps it reachable until replacement or context teardown. Store VM references in traced properties. A raw C allocation is invisible to GC. Capture does not add a positional argument.

## Status and effects

FVM_OK installs the entry. FVM_INVALID_ARGUMENT covers a missing context, empty or null name, null callback or foreign capture. Key normalization errors propagate. Allocation failure returns FVM_OUT_OF_MEMORY. Registration never calls the new function. Replacing the entry during a call affects subsequent lookups.

**At invocation** return 0 for undefined, 1 for the topmost value, or a negative FVM_Result for failure. Counts above 1 and selecting a result on an empty stack yield FVM_ERROR. Leave unused arguments in place. The older FVM_StackFunction has a different signature.

## Example

In lesson 1, use this expression as the return statement of `install`. The callback has static lifetime and requires no capture.

```c
return fvm_stack_register_cfunction(vm, "scale", scale, NULL);
```

[Working host](native-c-start.md) · [Error test](native-c-stack.md) · [API · Property write](native-c-api-values.md) · [Model](../../flashVM/doc/LUA_STYLE_API.md) · [Header](../../flashVM/include/flashvm/auxlib.h) · [Implementation](../../flashVM/src/capi/stack_c.cpp) · [Capture test](../../flashVM/tests/gc_api_stack_capture.c)

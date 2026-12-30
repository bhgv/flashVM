# FRE API · Contexts and ownership

[Русский](fre-c-api-context.ru.md) · [Course](fre-c-start.md)

![Create from owner to extension to context and release in the opposite order](images/fre-c-api-context.svg)

Link with `flashvm`. Use these synchronous calls on the VM owner thread. `FVM_Context` denotes the VM owner. `FVM_FREContext *` is a host instance. `FREContext` is the opaque token passed to extension callbacks. Do not cast one into another.

## Host API

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out);
FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out);
FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out);
FVM_Result fvm_fre_context_dispose(FVM_FREContext *context);
FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension);
```

**[Open](../../flashVM/doc/FVM_FRE_EXTENSION_OPEN.md)** takes the VM owner and a trusted initializer. It receives extension data, a required context initializer and an optional context finalizer from the callback. Its own `finalizer` parameter releases the shared extension data at close. Success writes an owned extension into `out`.

**[Create](../../flashVM/doc/FVM_FRE_CONTEXT_CREATE.md)** accepts a nullable UTF-8 type with at most 1024 bytes before NUL. NULL and an empty string are distinct. A table may contain 0–4096 entries. Supply unique, nonempty UTF-8 names with at most 1024 bytes each, then a NUL. Each entry requires a callable address. Invalid tables give `FVM_UNSUPPORTED`. Failure after entering the context initializer runs the supplied context finalizer, which must tolerate partial setup.

**[Function](../../flashVM/doc/FVM_FRE_CONTEXT_FUNCTION.md)** matches `length` bytes without NUL, case sensitively. The first lookup pins a private Function. The next lookup on that instance borrows the same object. Missing names give `FVM_NOT_FOUND`. For `"add"` pass 3, not 4. Lookup never calls the function.

**[Dispose](../../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.md)** revokes functions and finalizes an instance. **[Close](../../flashVM/doc/FVM_FRE_EXTENSION_CLOSE.md)** requires all instances to be disposed. Busy rejection with `FVM_INVALID_ARGUMENT` leaves the record available. A throwing finalizer gives `FVM_ERROR` and consumes the record just like success. Never retry a consumed handle. VM teardown detaches the host records. The owner thread must still dispose and close them, but no VM object pointer survives teardown.

On success the host calls return `FVM_OK`. Supply separate, writable output slots. Failed output-producing calls preserve them. Allocation failure can yield `FVM_OUT_OF_MEMORY`. See the [complete call sequence](fre-c-dispose.md).

## Callback API

```c
#include "flashvm/fre.h"

FREResult FREGetContextNativeData(FREContext context, void **out);
FREResult FRESetContextNativeData(FREContext context, void *data);
FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);
FREResult FRESetContextActionScriptData(FREContext context, FREObject value);
```

Use the current token in the context initializer, method or context finalizer. Each context starts with two empty slots. Passing NULL to a setter clears its slot. Invalid context or output pointers give `FRE_INVALID_ARGUMENT`. Outside an active context the result is `FRE_WRONG_THREAD`.

The [native setter](../../flashVM/doc/FRESETCONTEXTNATIVEDATA.md) stores one pointer. The [native getter](../../flashVM/doc/FREGETCONTEXTNATIVEDATA.md) borrows it. Arrange cleanup explicitly. A shared `functionData` pointer may have a different owner.

The [script setter](../../flashVM/doc/FRESETCONTEXTACTIONSCRIPTDATA.md) copies one primitive. A failed replacement leaves the old value intact. The [script getter](../../flashVM/doc/FREGETCONTEXTACTIONSCRIPTDATA.md) creates a fresh callback handle or returns NULL for null. A fresh handle costs space in the current call budget. Check `FRE_OK` on every access. The [counter](fre-c-counter.md) uses this slot to avoid native allocations.

[Previous](fre-c-dispose.md) · [Next](fre-c-api-values.md)

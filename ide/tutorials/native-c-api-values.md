# fvm_stack_setfield

[Русский](native-c-api-values.ru.md)

Assign the top stack value to a named property of an indexed object. The index is resolved before the write. Only a successful assignment consumes the top entry.

```c
#include "flashvm/auxlib.h"

FVM_Result fvm_stack_setfield(FVM_Stack *stack,
    int index, const char *name);
```

Link with `flashvm`. Available in the public C stack API, including headless builds. Run synchronously on the owning thread. No flags or cancellation mechanism.

![Success pops 42. A failed write keeps the top, so a second pop would be a separate operation.](images/native-c-api-values.svg)

## Parameters

**stack** — a live nonempty stack. In a callback, use its borrowed stack only for the current invocation. To create a target, `fvm_stack_newtable(stack)` pushes an ordinary object. Push the value after creating the object.

**index** — receiver position before the pop. With N entries, valid indices are 1 through N from the bottom and −N through −1 relative to the top. The selected value must have type FVM_VALUE_OBJECT. Zero is invalid. With a target followed by a number, the target is −2.

**name** — NUL-terminated property key valid for this call. For counted names use `fvm_stack_setfield_bytes(stack, index, name, size)` with the length in bytes, excluding the terminator. Embedded zero bytes are counted in that form.

## Return and ownership

FVM_OK means the assignment succeeded and the stack lost one entry. Do not pop the value again. FVM_INVALID_ARGUMENT covers a missing stack, bad index, wrong receiver type or null name. The setter also propagates object write errors, including FVM_OUT_OF_MEMORY. On failure it does not pop. This makes no rollback promise about side effects of a property setter.

The object belongs to the context. A successful write leaves the property on the object while dropping the stack's reference to the assigned value. Reading the property with `fvm_stack_getfield` pushes a value on success. A copied FVM_Value holding an object pointer does not itself pin that object.

## Example

In lesson 3, after pushing 42 above T, this code writes T.area and reads it back. The two successful operations together leave the original depth.

```c
rc = fvm_stack_setfield(s, -2, "area");
if (rc == FVM_OK)
{
    rc = fvm_stack_getfield(s, -1, "area");
}
```

[Complete calculation](native-c-table.md) · [API · Registration](native-c-api-callback.md) · [API · Module](native-c-api-module.md) · [Stack](../../flashVM/doc/STACK_API.md) · [Header](../../flashVM/include/flashvm/auxlib.h) · [Implementation](../../flashVM/src/capi/stack_c.cpp)

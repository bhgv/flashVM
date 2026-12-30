# C 3. Store a property on an object

[Русский](native-c-table.ru.md)

Now interpret 6 and 7 as sides of a rectangle. A future inspector might read several measurements by name. Create the first field, `area`, then read it back inside the callback. Keep returning a number so the same host checks the entire round trip.

![A new object T receives 42 under area. Reading it pushes 42 back.](images/native-c-table.svg)

## 1. Replace scale in main.c

Keep `install`, `rejects_text` and `main`. The name `newtable` describes the stack operation. The value created is an ordinary FlashVM object with properties.

```c
/* [GC:] EN: Store the product on a stack-rooted object, then read it.
 * RU: Записать произведение в объект на стеке и прочитать его. */
static int scale(FVM_Stack *s)
{
    double x;
    double factor;
    FVM_Result rc;
    if (fvm_stack_size(s) != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    rc = fvm_stack_checknumber(s, 1, &x);
    if (rc == FVM_OK)
    {
        rc = fvm_stack_checknumber(s, -1, &factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_newtable(s);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_pushnumber(s, x * factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_setfield(s, -2, "area");
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_getfield(s, -1, "area");
    }
    return rc == FVM_OK ? 1 : rc;
}
```

## 2. Trace the stack

Read each row of the picture from left to right. T stands for the object. Immediately after `newtable` it is the third entry. Pushing 42 puts T one place below the top, so the setter takes −2. A successful write consumes 42 and leaves T on top. Reading `area` at −1 adds the number again. Returning 1 selects only that number. The temporary object needs no manual free.

Run `cmake --build . --target native-lesson` and `./native-lesson` in `native-lab/build`. Expect 42. The bad text call stops before any object allocation.

**Find an index bug.** Temporarily change the setter index to −1. At that moment the top is a Number. Assignment returns FVM_INVALID_ARGUMENT and leaves the top in place. The code skips the read and propagates the error. Restore −2 and verify the good call again.

**Choose a lifetime.** To return the object instead, omit the getter and adapt the host to expect FVM_VALUE_OBJECT. A C pointer saved after the call is invisible to the collector. Keep a VM reference or pin the object before collection, then unpin when finished. Lesson 6 does this for a Function.

[Back · Errors](native-c-stack.md) · [Next · ABI](native-c-abi.md) · [API · setfield](native-c-api-values.md) · [GC roots](../../flashVM/doc/GC_NATIVE_ROOTS.md) · [Header](../../flashVM/include/flashvm/auxlib.h) · [Implementation](../../flashVM/src/capi/stack_c.cpp)

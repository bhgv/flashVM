# FRESetContextActionScriptData

**0.3104 · Shared data.** On a [host-issued object](FVM_FRE_CONTEXT_OBJECT.md) use `ctx.actionScriptData = value` or `ctx["actionScriptData"]`. The [native getter](FREGETCONTEXTACTIONSCRIPTDATA.md) and [setter](FRESETCONTEXTACTIONSCRIPTDATA.md) see the same slot. It starts as null and stays separate from native data and other contexts. Assignment accepts null, Boolean, Number, valid counted UTF-8 strings and supported local FRE objects. The adapter pins objects by identity, copies strings including embedded zero bytes and validates the replacement before releasing the old value. An unsupported value or exhausted FRE budget leaves the slot unchanged. Retained guest references lose access on disposal.

[Русский](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Read the value](FREGETCONTEXTACTIONSCRIPTDATA.md)

Save a primitive or local ActionScript object for later calls on the same extension
context. Each context has its own value, independent of its
[native pointer](FRESETCONTEXTNATIVEDATA.md).

```c
#include "flashvm/fre.h"

FREResult FRESetContextActionScriptData(FREContext context, FREObject value);
```

Link with `flashvm`. Call synchronously from a context initializer, an
extension function or a context finalizer. Use the exact `context` passed to
the active callback on this thread. The finalizer retains access during
[explicit disposal](FVM_FRE_CONTEXT_DISPOSE.md) even after VM teardown.

FlashVM accepts a Number, Boolean, String or already admitted local Object, Array, Vector, ByteArray or BitmapData handle from the current callback in `value`. NULL restores the initial ActionScript null. On `FRE_OK` a primitive is copied; an object gains a distinct GC pin and retains identity rather than being deep-copied. Replacement, clearing or disposal releases the pin. Owner teardown clears object slots before detaching, so a detached finalizer sees null for them; primitives remain available. The original handle expires upon callback return. Extra [call budget](FRE_ADAPTER.md) cost is the String copy including NUL, or sizeof([FVM_Value](../include/flashvm/value.h#L26)) for the object pin.

Failure keeps the previous value. With no active context on this thread the
result is `FRE_WRONG_THREAD`. A null or different context during a callback
gives `FRE_INVALID_ARGUMENT`. A stale or foreign non-null value handle gives
`FRE_INVALID_OBJECT`. Allocation failure or exceeding the remaining budget
gives `FRE_INSUFFICIENT_MEMORY`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md) or BitmapData view, the function returns `FRE_ILLEGAL_STATE`; after release the object can be saved.

## Example

In an extension function, [create a String](FRENEWOBJECTFROMUTF8.md) using
all four bytes of the literal, including its terminator. Save it and return
the temporary handle to the current caller. Either failure returns null.

```c
const uint8_t text[] = "A\0B";
FREObject value;
if (FRENewObjectFromUTF8((uint32_t)sizeof(text), text, &value) != FRE_OK ||
    FRESetContextActionScriptData(context, value) != FRE_OK)
{
    return NULL;
}
return value;
```

A [later call](FREGETCONTEXTACTIONSCRIPTDATA.md) can read all three payload
bytes. To clear the saved copy, call `FRESetContextActionScriptData(context, NULL)`
and check for `FRE_OK`. No manual deallocation is necessary.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_script_data.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WS29f3309f46569b4e-4cb623c712ab5e02628-7fff.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->

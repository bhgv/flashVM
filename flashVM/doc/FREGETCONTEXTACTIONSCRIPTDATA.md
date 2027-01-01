# FREGetContextActionScriptData

**0.3104 · Shared data.** On a [host-issued object](FVM_FRE_CONTEXT_OBJECT.md) use `ctx.actionScriptData = value` or `ctx["actionScriptData"]`. The [native getter](FREGETCONTEXTACTIONSCRIPTDATA.md) and [setter](FRESETCONTEXTACTIONSCRIPTDATA.md) see the same slot. It starts as null and stays separate from native data and other contexts. Assignment accepts null, Boolean, Number, valid counted UTF-8 strings and supported local FRE objects. The adapter pins objects by identity, copies strings including embedded zero bytes and validates the replacement before releasing the old value. An unsupported value or exhausted FRE budget leaves the slot unchanged. Retained guest references lose access on disposal.

[Русский](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Save or clear the value](FRESETCONTEXTACTIONSCRIPTDATA.md)

Read a Number, Boolean, String, null or admitted local object from an extension context. Primitives are copied; objects preserve identity and are GC-pinned. After VM destruction an object slot becomes null. The native pointer is independent.

```c
#include "flashvm/fre.h"

FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);
```

Link with `flashvm`. Call synchronously from a context initializer, an
extension function or a context finalizer. Use the exact `context` passed to
the active callback on this thread. The finalizer retains access during
[explicit disposal](FVM_FRE_CONTEXT_DISPOSE.md) even after VM teardown.
Supply a non-null `out` pointing to a writable `FREObject` variable.

On `FRE_OK`, `*out` receives NULL for ActionScript null, including the initial
and cleared states. Each read of a non-null value creates a fresh handle
for this callback. It costs one [`FVM_Value`](../include/flashvm/value.h#L26) from the
[call budget](FRE_ADAPTER.md) plus a String's UTF-8 bytes and terminator
when applicable. Return the handle or use it within this callback. Never
free it or save it for another call. Reading leaves the stored value intact.

Failure leaves `*out` unchanged. With no active context on this thread the
result is `FRE_WRONG_THREAD`. A null or different context or a null output
pointer during a callback gives `FRE_INVALID_ARGUMENT`. Allocation failure
or exceeding the remaining budget gives `FRE_INSUFFICIENT_MEMORY`. Reserving
a handle may briefly wait for the registry lock. Exhausted handle identifiers
give `FRE_ILLEGAL_STATE`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md),
the function returns `FRE_ILLEGAL_STATE`.

Reading an object costs an additional sizeof([FVM_Value](../include/flashvm/value.h#L26)) for an independent frame root, so a previously issued token survives clearing the slot in the same callback. If it no longer meets admission requirements, the get returns FRE_TYPE_MISMATCH.

## Example

After the [save example](FRESETCONTEXTACTIONSCRIPTDATA.md), call a second
extension function on the same context. Get a fresh handle, then check the
[length and bytes](FREGETOBJECTASUTF8.md) before returning the String.
The function returns null if the read fails or the text differs.

```c
FREObject value;
const uint8_t *bytes;
uint32_t length;
if (FREGetContextActionScriptData(context, &value) != FRE_OK ||
    FREGetObjectAsUTF8(value, &length, &bytes) != FRE_OK ||
    length != 4 || bytes[0] != 'A' || bytes[1] != 0 ||
    bytes[2] != 'B' || bytes[3] != 0)
{
    return NULL;
}
return value;
```

The embedded zero belongs to the text. Only the last byte terminates it.
Using `strlen` would report 1 and hide the final letter.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_script_data.cpp) · [AIR reference](https://docs.ruffle.rs/en_US/air/extensions/WS29f3309f46569b4e6387539312ab5db80a1-8000.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->

# fvm_native_lease_create

[Русский](FVM_NATIVE_LEASE_CREATE.ru.md) · [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private)

```c
#include "flashvm/native_lease.h"
#include "flashvm/function.h"

FVM_Result fvm_native_lease_create(FVM_Context *context, FVM_NativeFunction callback,
    void *userdata, FVM_Object *capture, FVM_Object **function, FVM_NativeLease *out);
```

Link with flashvm. Use only on the context owner thread, outside collection and teardown. No flags or default arguments.

Create a Function from a trusted host callback without publishing a name.
Pass the owning context, a non-null callback, its borrowed userdata (possibly NULL)
and an optional capture object owned by the same context. The callback receives the
usual receiver, argument vector and writable result. Keep its code and userdata
alive through successful revocation or owner destruction. The VM traces capture
until then, even if the Function becomes unreachable. The Function itself needs a
root before collection. Supply separate writable function and out slots for the
object and the nonzero local token. Every call creates a distinct registration.

[FVM_OK](../include/flashvm/flashvm.h#L44) sets both slots. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers an unavailable owner, foreign
capture, missing callback or missing output. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers allocation
or identity exhaustion. Failure leaves both outputs intact. A busy registration
cannot be revoked. After successful [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L48), saved copies return
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). The host entry point leaves negotiated tables v1 through v3 intact.

## Example

With a zero-argument callback, ctx, state and [FVM_Value](../include/flashvm/value.h#L26) value in scope, call once and retire the token even if the callback fails. Keep state alive on a failed revoke.

```c
FVM_Object *fn;
FVM_NativeLease id;
FVM_Result status = fvm_native_lease_create(ctx, callback, state, NULL, &fn, &id);
if (status == FVM_OK)
{
    status = fvm_function_invoke(ctx, fn, NULL, 0, NULL, &value);
    if (fvm_native_lease_revoke(ctx, id) != FVM_OK)
    {
        return FVM_ERROR;
    }
}
return status;
```

[Implementation](../src/capi/native_lease.cpp) · [Runnable test](../tests/native_lease.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../include/flashvm/native_lease.h#L48) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->

# fvm_styxrpc_module_lease

[Русский](FVM_STYXRPC_MODULE_LEASE.ru.md) · [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private)

```c
#include "flashvm/styxrpc_module.h"
#include "flashvm/function.h"

FVM_Result fvm_styxrpc_module_lease(FVM_Context *context, FVM_Object *proxy,
    const char *name, FVM_Object **function, FVM_NativeLease *out);
```

Link with flashvm_styxrpc (FVM_ENABLE_STYXRPC=ON). Use only on the context owner thread, outside collection and teardown. No flags or default arguments.

Bind one export from a live proxy returned by [fvm_styxrpc_module_load](../include/flashvm/styxrpc_module.h#L79) or the
same typed loader. Pass its context, the proxy and a nonempty NUL-terminated
name. Matching uses the verified declaration, case-sensitive and exact, even
if a property was replaced. No interface fetch or remote call occurs here.
Supply separate writable function and out slots for the Function and local
revocation token. Each binding keeps the original proxy and directory alive.
Root the Function before GC and keep the borrowed session and any reverse
dispatcher alive until all users have finished.

[FVM_OK](../include/flashvm/flashvm.h#L44) sets both outputs. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means an undeclared name.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers a foreign, closed or invalid proxy, invalid name,
unavailable owner or missing output. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) means allocation or
identity exhaustion. Failure preserves both slots. Invoke through the existing
typed adapter, which may wait for the configured deadline. Conversion and remote
errors propagate without automatic retry. Revoke one token with [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L48)
or unload the whole proxy. Saved revoked Functions return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) locally.

[One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md).

## Example

Use the rooted limbo.dis proxy from the integration example in ctx. The immediate call returns 42 in value. Revoking this token leaves the proxy usable.

```c
FVM_Object *fn;
FVM_NativeLease id;
FVM_Value arg, value;
FVM_Result status = fvm_styxrpc_module_lease(ctx, proxy, "next", &fn, &id);
if (status != FVM_OK)
{
    return status;
}
fvm_value_number(&arg, 41);
status = fvm_function_invoke(ctx, fn, NULL, 1, &arg, &value);
if (fvm_native_lease_revoke(ctx, id) != FVM_OK)
{
    return FVM_ERROR;
}
return status;
```

[Implementation](../src/styxrpc/module_import.c) · [Runnable test](../tests/styxrpc/module-lease.cpp)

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
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../include/flashvm/native_lease.h#L48) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_load` | function | [include/flashvm/styxrpc_module.h:79](../include/flashvm/styxrpc_module.h#L79) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->

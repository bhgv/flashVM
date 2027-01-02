# fvm_native_module_function

[Русский](FVM_NATIVE_MODULE_FUNCTION.ru.md) · [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private)

```c
#include "flashvm/native_module.h"
#include "flashvm/function.h"

FVM_Result fvm_native_module_function(FVM_NativeModule *module, size_t export_index,
    FVM_Object *capture, FVM_Object **function);
```

Link with flashvm. Use only on the context owner thread, outside collection and teardown. No flags or default arguments.

Take a private Function from an open trusted module. Use a zero-based export_index
below [fvm_native_module_export_count](../include/flashvm/native_module.h#L148). The optional capture must belong to the
module owner. Pass a writable function slot. Root its result before GC. Existing
globals keep their values. The module tracks this registration alongside named
ones through [fvm_native_module_close](../include/flashvm/native_module.h#L196). The host receives no individual token.

[FVM_OK](../include/flashvm/flashvm.h#L44) creates one independent Function. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers missing,
detached or busy handles, invalid exports, a foreign capture or missing output.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers the ledger or lease allocation. Failure preserves the
output. Closing a busy module fails atomically. After close, calls through a
saved Function return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Keep host userdata alive until close.
Requires the local loader on a supported host. The exercised backend is Linux x64.

[One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md).

## Example

For the fixture opened with its State, export 1 adds 40. Invoke immediately in ctx, inspect value (42), then close module in the caller on either path.

```c
FVM_Object *fn;
FVM_Value arg, value;
FVM_Result status = fvm_native_module_function(module, 1, NULL, &fn);
if (status != FVM_OK)
{
    return status;
}
fvm_value_number(&arg, 2);
return fvm_function_invoke(ctx, fn, NULL, 1, &arg, &value);
```

[Implementation](../src/capi/native_module.cpp) · [Runnable test](../tests/native_module/avm2.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:148](../include/flashvm/native_module.h#L148) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../include/flashvm/native_module.h#L175) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:20](../src/capi/native_module.cpp#L20) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->

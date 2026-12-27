# fvm_native_api_query

[Русский](FVM_NATIVE_API_QUERY.ru.md) · [Concept](NATIVE_API.md) · [Tutorial](../examples/extending/native_api/README.md)

```c
#include "flashvm/native_api.h"

FVM_Result fvm_native_api_query(unsigned long requested_version,
    unsigned long required_core_abi, FVM_NativeApiV1 *out);
```

Link against FlashVM (static or shared). The caller must already be in the
same process and compatible with the host's native ABI.

| Parameter | Description |
| --- | --- |
| requested_version | [FVM_NATIVE_API_VERSION_1](../include/flashvm/native_api.h#L16), the fixed table layout version. |
| required_core_abi | Required FVM ABI version, normally [FVM_ABI_VERSION](../include/flashvm/flashvm.h#L25) from the compiled headers; compared with [fvm_abi_version](../include/flashvm/flashvm.h#L66)(). |
| out | Caller-owned writable [FVM_NativeApiV1](../include/flashvm/native_api.h#L26) with struct_size initialized to exact sizeof. |

Returns [FVM_OK](../include/flashvm/flashvm.h#L44) when all native addresses and version fields are copied.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) means null output or mismatched size.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) means an incompatible requested version or core ABI.
On failure no output field is changed. The query requires no context,
does not allocate, load code, grant permission, invoke callbacks or read
files. It is reentrant for independent outputs. The table may be copied
locally, but its pointers are not transferable across process boundaries.
Function calls obey each original API's thread and lifetime constraints.

Keep the FlashVM library loaded while using the table. The query does not
retain a library or register/unregister callbacks, contexts or module leases.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `fvm_abi_version` | function | [include/flashvm/flashvm.h:66](../include/flashvm/flashvm.h#L66) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../include/flashvm/native_api.h#L86) |
| `FVM_NATIVE_API_VERSION_1` | macro / define | [include/flashvm/native_api.h:16](../include/flashvm/native_api.h#L16) |
| `FVM_NativeApiV1` | struct | [include/flashvm/native_api.h:26](../include/flashvm/native_api.h#L26) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->

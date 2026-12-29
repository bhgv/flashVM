# fvm_styxrpc_dis_info

[Русский](STYX_RPC_DIS_INFO_C.ru.md) · [Declaration](../include/flashvm/styxrpc_module.h#L97) · [Implementation](../src/styxrpc/module_info.c#L262) · [Guide](STYX_RPC_MODULE_INFO.md)

```c
#include <flashvm/styxrpc_module.h>

FVM_Result fvm_styxrpc_dis_info(FVM_Context *context,
    const void *image, size_t size, FVM_Value *out);
```

Link the `flashvm_styxrpc` bridge built with `FVM_ENABLE_STYXRPC`. Supply the live FlashVM owner `context`, a readable `image` buffer and its exact length `size` in bytes, and a writable `out`. All pointers are required. Supply stable image bytes for the duration of the call. An unrecognized footer returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) with an undefined value. This operation does not check executable Dis instructions.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) with metadata yields a local Object with `name`, `source` and [symbol](STYX_RPC_INFO_SYMBOL.md). Invalid arguments or a malformed recognized section yield [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Allocation uses the owner's heap and native storage, and can return [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) or another underlying FlashVM error. Use `out` on success and root a returned Object before subsequent allocating operations. Release the original buffer after the call. The host needs no Styx session for this operation, and the call neither loads nor executes the image.

```c
FVM_Value info;
FVM_Result status = fvm_styxrpc_dis_info(context, bytes, length, &info);
if (status == FVM_OK && info.type == FVM_VALUE_OBJECT)
{
    /* Store or root info using the usual FlashVM rules. */
}
```

[Raw format](../../lib/styxrpc/DIS_INTERFACE.md) · [Opened-image variant](STYX_RPC_FILE_MODULEINFO.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_dis_info` | function | [include/flashvm/styxrpc_module.h:120](../include/flashvm/styxrpc_module.h#L120) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../include/flashvm/value.h#L21) |
<!-- source-links:end -->

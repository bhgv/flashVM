# fvm_runtime_copy_bytes

[Русский](FVM_RUNTIME_COPY_BYTES.ru.md) · [Design](COMPUTE_ACCELERATION.md)

```c
#include "flashvm/acceleration.h"
FVM_Result fvm_runtime_copy_bytes(const FVM_Runtime *runtime, void *destination,
    const void *source, size_t size);
```

Move size bytes synchronously, with memmove overlap semantics. runtime is
borrowed and live; destination and source must name accessible memory for all
size bytes, owned by caller and stable until return. At zero size both may
be null. [FVM_OK](../include/flashvm/flashvm.h#L44) means all bytes moved or a no-op; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) if
runtime is null or nonzero size has null buffers. No VM mutation; the admitted trusted DMA callback may be invoked. Destination contents are unchanged on invalid arguments.
No asynchronous ownership; caller must coordinate concurrent access to buffers
and runtime lifetime. Copy uses the calibrated CPU/libc policy; overlap always
uses libc. For a large disjoint transfer an admitted [host DMA provider](COMPUTE_PROVIDER.md) may perform the synchronous copy; refusal triggers complete CPU replay.

[Source declaration](../include/flashvm/acceleration.h) · [Example](../examples/embedding/compute_acceleration/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:288](../src/core/runtime.hpp#L288) |
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->

# fvm_runtime_copy_backend

[Русский](FVM_RUNTIME_COPY_BACKEND.ru.md) · [Design](COMPUTE_ACCELERATION.md)

```c
#include "flashvm/acceleration.h"
FVM_Result fvm_runtime_copy_backend(const FVM_Runtime *runtime, unsigned int *backend);
```

Read the immutable explicit SIMD copy choice. PORTABLE means libc, which may be vectorized internally; it is not a claim about missing CPU capabilities.

runtime — borrowed live runtime; backend — non-null caller-owned unsigned integer output. [FVM_OK](../include/flashvm/flashvm.h#L44) writes the code (0–3); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) on null arguments, output unchanged. No allocation, callback, context/GC mutation or blocking work. Calls can run concurrently with contexts while the runtime lives; never race destruction.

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
| `FVM_Runtime` | struct | [src/core/runtime.hpp:286](../src/core/runtime.hpp#L286) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
<!-- source-links:end -->

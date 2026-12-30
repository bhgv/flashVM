# fvm_runtime_compute_info

[Русский](FVM_RUNTIME_COMPUTE_INFO.ru.md) · [Provider architecture](COMPUTE_PROVIDER.md)

```c
#include "flashvm/compute_provider.h"
FVM_Result fvm_runtime_compute_info(const FVM_Runtime *runtime,
    unsigned int *capabilities, unsigned int *fft_lengths);
```

Read immutable admission evidence for the live runtime: capabilities is the
OR of admitted HOST_FFT (1), HOST_DMA (2), OPENCL_FFT (4), or zero.
fft_lengths is the bit mask log2(power-of-two length) for available dedicated
FFTs (bit 1 = 2, bit 11 = 2048). Both distinct caller-owned output variables
required. [FVM_OK](../include/flashvm/flashvm.h#L44) writes both; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) on null/alias, no mutation.
No callback, allocation or blocking. Query while runtime lives, with no
race against destruction. An admitted callback may later refuse or a GPU
may retire; CPU fallback is normal. Does not report current hardware activity
or claim that every copy is a DMA transfer.

[Declaration](../include/flashvm/compute_provider.h) · [Example](../examples/embedding/compute_acceleration/README.md).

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
| `FVM_Runtime` | struct | [src/core/runtime.hpp:289](../src/core/runtime.hpp#L289) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
<!-- source-links:end -->

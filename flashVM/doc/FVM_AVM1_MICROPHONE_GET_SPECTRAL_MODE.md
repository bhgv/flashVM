# fvm_avm1_microphone_get_spectral_mode

[Русский](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.ru.md) · [Algorithm](MICROPHONE_SPECTRAL.md)

```c
#include "flashvm/microphone_spectral.h"
FVM_Result fvm_avm1_microphone_get_spectral_mode(FVM_Context *context,
    unsigned int *mode, unsigned int *latency_samples);
```

Read the current granted source's mode and nominal algorithmic delay in
capture samples, to two distinct caller-owned unsigned integer outputs on
the owner thread. OFF has zero delay; FFT 5_TO_3 has one window, 256/512/
1024/2048 samples depending on capture rate. This is not a measurement
of device, network or end-to-end latency. The query makes no device or script call.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44) writes both; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) no registered source;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context/phase, null or aliased outputs.
Failed calls preserve both outputs. [Set mode](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../include/flashvm/microphone_spectral.h#L38) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

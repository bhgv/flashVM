# fvm_avm1_microphone_set_spectral_mode

[Русский](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.ru.md) · [Algorithm](MICROPHONE_SPECTRAL.md)

```c
#include "flashvm/microphone_spectral.h"
FVM_Result fvm_avm1_microphone_set_spectral_mode(FVM_Context *context, unsigned int mode);
```

Owner-thread trusted host call, outside script/GC/release/destruction.
Set the current registered microphone to [FVM_MICROPHONE_SPECTRAL_OFF](../include/flashvm/microphone_spectral.h#L14)
(default) or [FVM_MICROPHONE_SPECTRAL_5_TO_3](../include/flashvm/microphone_spectral.h#L15) (experimental FFT separation).
A repeated set is a no-op, not a filter reset. Enable allocates one bounded
filter and precomputes tables; disable frees it. It does not open a device,
enable capture, override script echo preference or grant more permissions.
A new/revoked source does not preserve the old mode. Filter output replaces
the existing capture PCM before activity measurement, monitor and publication.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44) accepted; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) no grant;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context/phase/mode; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46)
filter allocation or configured memory limit; [FVM_ERROR](../include/flashvm/flashvm.h#L45) unexpected
unsupported internal capture rate. Errors preserve the previous mode.
Use [get mode](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.md) to read nominal latency.

[Implementation](../src/standard/microphone_spectral_api.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../include/flashvm/microphone_spectral.h#L29) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MICROPHONE_SPECTRAL_5_TO_3` | macro / define | [include/flashvm/microphone_spectral.h:15](../include/flashvm/microphone_spectral.h#L15) |
| `FVM_MICROPHONE_SPECTRAL_OFF` | macro / define | [include/flashvm/microphone_spectral.h:14](../include/flashvm/microphone_spectral.h#L14) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

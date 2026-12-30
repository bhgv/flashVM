# fvm_runtime_acceleration

[English](FVM_RUNTIME_ACCELERATION.md) · [Устройство](COMPUTE_ACCELERATION.ru.md)

```c
#include "flashvm/acceleration.h"
FVM_Result fvm_runtime_acceleration(const FVM_Runtime *runtime, unsigned int *backend);
```

Прочитать неизменный backend baseline/SSE2/AVX2/NEON, выбранный при создании среды для FFT микрофона и микшера.

runtime — заимствованная живая среда; backend — ненулевой выходной указатель на unsigned int владельца. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает код (0–3); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при null, результат не меняется. Нет выделения, callback, изменения контекста/GC или блокировки. Допустимо параллельно с контекстами до уничтожения среды.

[Source declaration](../include/flashvm/acceleration.h) · [Example](../examples/embedding/compute_acceleration/README.ru.md).
Запрос описывает CPU fallback, не допуск отдельного ускорителя: [fvm_runtime_compute_info](FVM_RUNTIME_COMPUTE_INFO.ru.md).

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
| `fvm_runtime_acceleration` | function | [include/flashvm/acceleration.h:26](../include/flashvm/acceleration.h#L26) |
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
<!-- source-links:end -->

# fvm_runtime_compute_info

[English](FVM_RUNTIME_COMPUTE_INFO.md) · [Устройство адаптера](COMPUTE_PROVIDER.ru.md)

```c
#include "flashvm/compute_provider.h"
FVM_Result fvm_runtime_compute_info(const FVM_Runtime *runtime,
    unsigned int *capabilities, unsigned int *fft_lengths);
```

Прочитать неизменные результаты допуска живой среды: capabilities — OR
допущенных HOST_FFT (1), HOST_DMA (2), OPENCL_FFT (4), либо ноль.
fft_lengths — маска по log2(длины степени двойки) доступных отдельных FFT
(бит 1 = 2, бит 11 = 2048). Два различных выходных указателя владельца
обязательны. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает оба; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при null/alias,
выходы неизменны. Без callback, выделения или блокировки. Вызывать пока
жива среда, не параллельно с уничтожением. Допущенный callback может
впоследствии отказаться, GPU может отключиться; CPU fallback штатный.
Не измеряет текущую аппаратную активность и не заявляет DMA каждой копии.

[Объявление](../include/flashvm/compute_provider.h) · [Пример](../examples/embedding/compute_acceleration/README.ru.md).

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
| `fvm_runtime_compute_info` | function | [include/flashvm/compute_provider.h:82](../include/flashvm/compute_provider.h#L82) |
<!-- source-links:end -->

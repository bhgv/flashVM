# fvm_avm1_microphone_get_spectral_mode

[English](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.md) · [Алгоритм](MICROPHONE_SPECTRAL.ru.md)

```c
#include "flashvm/microphone_spectral.h"
FVM_Result fvm_avm1_microphone_get_spectral_mode(FVM_Context *context,
    unsigned int *mode, unsigned int *latency_samples);
```

Прочитать текущий режим разрешённого источника и номинальную задержку в
отсчётах захвата в две разные переменные unsigned int вызывающего,
в потоке владельца. OFF имеет нулевую задержку; FFT 5_TO_3 — одно окно,
256/512/1024/2048 отсчётов в зависимости от частоты. Это не измерение
задержек устройства, сети или сквозной задержки. Без вызовов устройства
или сценария.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44) записывает оба; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет источника;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный контекст/фаза, null или совпадающие
указатели. При ошибке оба значения неизменны.
[Установка режима](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../include/flashvm/microphone_spectral.h#L38) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

# fvm_avm1_microphone_echo_requested

[English](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md) · [Микрофон](AVM1_MICROPHONE.ru.md#подавление-эха) · [Пример C90](../examples/embedding/microphone_reference/README.ru.md)

```c
#include "flashvm/avm1_microphone.h"
FVM_Result fvm_avm1_microphone_echo_requested(FVM_Context *context, int *out);
```

Прочитать запрос подавления эха скриптом для текущего зарегистрированного микрофона между вызовами сценария/GC в потоке владельца. Значение 1 — запрошено, 0 — нет. Это не сведения об аппаратном, системном или платформенном AEC. Регистрация явная через [fvm_avm1_set_microphone_source](../include/flashvm/avm1_microphone.h#L27); разрешение и устройство не приобретаются.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44) записывает out; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — микрофон не зарегистрирован; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный/небезопасный контекст или null out. При отказе out неизменен. Значение не зависит от mute и запроса частоты захвата. Прочитайте его перед получением опорного сигнала для [fvm_avm1_microphone_frame_with_reference](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md); между вызовами сценарий может изменить запрос.

[Реализация](../src/standard/microphone_pcm.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_echo_requested` | function | [include/flashvm/avm1_microphone.h:73](../include/flashvm/avm1_microphone.h#L73) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:89](../include/flashvm/avm1_microphone.h#L89) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

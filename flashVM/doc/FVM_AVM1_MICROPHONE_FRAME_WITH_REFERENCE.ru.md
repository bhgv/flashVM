# fvm_avm1_microphone_frame_with_reference

[English](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md) · [Захват без опоры](FVM_AVM1_MICROPHONE_FRAME.ru.md) · [Пример C90](../examples/embedding/microphone_reference/README.ru.md)

```c
#include "flashvm/avm1_microphone.h"
FVM_Result fvm_avm1_microphone_frame_with_reference(FVM_Context *context,
    const FVM_MediaFrame *frame, const short *reference, size_t count);
```

Передать захваченный блок PCM в потоке владельца по тому же контракту, что [fvm_avm1_microphone_frame](../include/flashvm/avm1_microphone.h#L64). Дополнительно подать моно S16 в порядке байтов машины уже проигранного аудио с частотой [FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ](../include/flashvm/avm1_microphone.h#L19) (4000 Гц), начиная со старых отсчётов. Count от 0 до [FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES](../include/flashvm/avm1_microphone.h#L20) (1024, 256 мс). Хост формирует опору по фактическим часам вывода, не использует поставленное в очередь, но ещё не проигранное аудио. Count 0 — без опоры. Null frame (mute) требует count 0. Оба буфера должны быть доступны до возврата; VM их не удерживает.

Если микрофон [запросил подавление](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.ru.md), существующий ограниченный корреляционный регулятор использует опору до измерения, публикации и прослушивания. Совпадающий сигнал может снижаться до четверти амплитуды; несовпадающая, отсутствующая или недостаточная опора плавно возвращает единичное усиление. Отключение подавления восстанавливает нормальное усиление. Это не полнодуплексный адаптивный AEC; устройства не открываются и не настраиваются. Хост сохраняет собственный захват и микшер.

**Результаты:** как у [fvm_avm1_microphone_frame](../include/flashvm/avm1_microphone.h#L64), включая [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при превышении count, положительном count с null reference или передаче опоры вместе с mute. Неверная опора отклоняется до изменений захвата или callback. Нет источника — [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). [FVM_OK](../include/flashvm/flashvm.h#L44) включает корректный блок без активных получателей.

[Нативный тест PCM](../tests/microphone_echo_public.cpp) · [Общий подавитель](../src/standard/microphone_echo.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES` | macro / define | [include/flashvm/avm1_microphone.h:20](../include/flashvm/avm1_microphone.h#L20) |
| `FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ` | macro / define | [include/flashvm/avm1_microphone.h:19](../include/flashvm/avm1_microphone.h#L19) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:89](../include/flashvm/avm1_microphone.h#L89) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

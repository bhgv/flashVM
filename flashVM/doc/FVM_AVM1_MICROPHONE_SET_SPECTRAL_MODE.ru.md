# fvm_avm1_microphone_set_spectral_mode

[English](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md) · [Алгоритм](MICROPHONE_SPECTRAL.ru.md)

```c
#include "flashvm/microphone_spectral.h"
FVM_Result fvm_avm1_microphone_set_spectral_mode(FVM_Context *context, unsigned int mode);
```

Доверенный хост, поток владельца вне сценария/GC/освобождения/завершения.
Задать текущему зарегистрированному микрофону [FVM_MICROPHONE_SPECTRAL_OFF](../include/flashvm/microphone_spectral.h#L14)
(по умолчанию) или [FVM_MICROPHONE_SPECTRAL_5_TO_3](../include/flashvm/microphone_spectral.h#L15) (экспериментальное
FFT-разделение). Повторная установка ничего не меняет и не сбрасывает
фильтр. Включение выделяет один ограниченный фильтр и готовит таблицы;
выключение освобождает память. Устройство не открывается, захват не
включается, запрос скрипта и разрешения не меняются. Новое/отозванное
разрешение не сохраняет старый режим. Выход фильтра заменяет PCM до
измерения активности, прослушивания и публикации.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44) — принято; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет разрешения;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — контекст/фаза/режим неверны; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) —
не хватает памяти или ограничение конфигурации; [FVM_ERROR](../include/flashvm/flashvm.h#L45) —
неожиданная неподдержанная внутренняя частота. Ошибки сохраняют режим.
[Чтение режима](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.ru.md) сообщает задержку.

[Реализация](../src/standard/microphone_spectral_api.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../include/flashvm/microphone_spectral.h#L29) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MICROPHONE_SPECTRAL_5_TO_3` | macro / define | [include/flashvm/microphone_spectral.h:15](../include/flashvm/microphone_spectral.h#L15) |
| `FVM_MICROPHONE_SPECTRAL_OFF` | macro / define | [include/flashvm/microphone_spectral.h:14](../include/flashvm/microphone_spectral.h#L14) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

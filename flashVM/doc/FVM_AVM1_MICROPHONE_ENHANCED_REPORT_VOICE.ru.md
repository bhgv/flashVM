# fvm_avm1_microphone_enhanced_report_voice

[English](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Обновить подтверждённое наблюдение VAD без замены адаптера, изменения ожидающего запроса или выполнения гостя.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_report_voice(FVM_Context *context, int detected);
```

context — безопасная точка владельца вне гостя/GC; detected — -1 недоступно/выключено, 0 нет голоса, 1 есть голос. Сообщать только для текущего инициализированного процессора; прекратить сообщения старого при замене. [FVM_OK](../include/flashvm/flashvm.h#L44) обновлено, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) нет активного адаптера, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) неверные контекст/значение. Без блокировок и выделения.

## Пример

```c
FVM_Result result = fvm_avm1_microphone_enhanced_report_voice(context, measured_voice);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

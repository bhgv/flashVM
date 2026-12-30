# fvm_avm1_microphone_enhanced_adapter

[English](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Объявить уже инициализированный адаптер активного микрофона хоста. Нулевая маска и effective = null отзывают его. Регистрация сбрасывает ticket и старое усиление подавителя; не открывает и не закрывает устройство.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_adapter(FVM_Context *context, unsigned int modes,
    const FVM_MicrophoneEnhancedOptions *effective);
```

context — живой контекст владельца вне выполнения/GC. modes — маска FVM_MIC_ENHANCED_MODE_*, хотя бы один не-OFF, неизвестные биты отклоняются. effective — копируемая структура с верным размером, поддерживаемым режимом, echo_path_ms 128/256, non_linear_processing 0/1 и is_voice_detected -1/0/1. Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) без активного источника или [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) без изменения состояния.

## Пример

```c
/* actual_options comes from an initialized processor. */
FVM_Result result = fvm_avm1_microphone_enhanced_adapter(context, modes, &actual_options);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

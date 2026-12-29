# fvm_avm1_microphone_enhanced_init

[English](FVM_AVM1_MICROPHONE_ENHANCED_INIT.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Инициализировать независимую структуру с размером ABI, режимом fullDuplex, эхотрактом 128 мс, включённой нелинейной обработкой и VAD -1. Контекст и устройство не нужны.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_init(FVM_MicrophoneEnhancedOptions *out);
```

out — доступная для записи структура вызывающей стороны. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null, иначе [FVM_OK](../include/flashvm/flashvm.h#L44). Не выделяет память, не блокируется и не обращается к VM.

## Пример

```c
FVM_MicrophoneEnhancedOptions options;
FVM_Result result = fvm_avm1_microphone_enhanced_init(&options);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_init` | function | [include/flashvm/avm1_microphone.h:128](../include/flashvm/avm1_microphone.h#L128) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

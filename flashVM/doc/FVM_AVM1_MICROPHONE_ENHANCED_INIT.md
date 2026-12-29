# fvm_avm1_microphone_enhanced_init

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_INIT.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Initialize an independent option structure with ABI size, full-duplex mode, 128 ms echo path, nonlinear processing enabled and voice status -1. No context or device is needed.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_init(FVM_MicrophoneEnhancedOptions *out);
```

out — a caller-owned writable structure. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null; otherwise [FVM_OK](../include/flashvm/flashvm.h#L44). Does not allocate, block or access the VM.

## Example

```c
FVM_MicrophoneEnhancedOptions options;
FVM_Result result = fvm_avm1_microphone_enhanced_init(&options);
```

[Implementation](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.md).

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

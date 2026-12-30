# fvm_avm1_microphone_enhanced_adapter

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Declare an already initialized enhanced processing adapter for the active host microphone. Set zero modes plus null effective to revoke it. Registration resets pending tickets and the legacy echo gain; it does not open or close any device.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_adapter(FVM_Context *context, unsigned int modes,
    const FVM_MicrophoneEnhancedOptions *effective);
```

context — live owner thread, outside VM execution/GC. modes — FVM_MIC_ENHANCED_MODE_* bitmask, at least one non-OFF mode; unknown bits rejected. effective — copied struct with correct size, supported mode, echo_path_ms 128/256, non_linear_processing 0/1 and is_voice_detected -1/0/1. Returns [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) without active source, or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) without modifying state.

## Example

```c
/* actual_options comes from an initialized processor. */
FVM_Result result = fvm_avm1_microphone_enhanced_adapter(context, modes, &actual_options);
```

[Implementation](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

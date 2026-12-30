# fvm_avm1_microphone_enhanced_complete

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Complete a taken request. Non-null effective describes the real applied settings; null rejects and preserves previous confirmed state. New requests and replacement/revocation invalidate old tickets; rejecting stale acknowledgement cannot undo external physical device changes.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_complete(FVM_Context *context, unsigned long ticket,
    const FVM_MicrophoneEnhancedOptions *effective);
```

context — owner safe point outside guest execution and GC. ticket — exact nonzero last taken ticket; effective — valid copied actual settings (or null). [FVM_OK](../include/flashvm/flashvm.h#L44) completed, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) stale/untaken ticket or unavailable source, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context/ticket/settings. Invalid settings leave the taken request outstanding; no allocation or guest callback.

## Example

```c
FVM_Result result = fvm_avm1_microphone_enhanced_complete(context, ticket, &actual_options);
```

[Implementation](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

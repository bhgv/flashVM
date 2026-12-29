# fvm_avm1_microphone_enhanced_report_voice

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Update the confirmed voice detection observation without replacing the adapter, changing a pending request, or running guest code.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_report_voice(FVM_Context *context, int detected);
```

context — owner safe point outside guest execution/GC; detected — -1 unavailable/disabled, 0 absent, 1 present. Report only for the current initialized processor; stop old device reports on replacement. [FVM_OK](../include/flashvm/flashvm.h#L44) updated, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) no active enhanced adapter, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context/value. Nonblocking, no allocation.

## Example

```c
FVM_Result result = fvm_avm1_microphone_enhanced_report_voice(context, measured_voice);
```

[Implementation](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

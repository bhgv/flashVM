# fvm_avm1_microphone_enhanced_take

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Take the most recent pending request once, with a nonzero context-unique ticket. Taking is not confirmation. Apply to the actual adapter before the next guest call, or cancel superseded asynchronous work.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_take(FVM_Context *context, unsigned long *ticket,
    FVM_MicrophoneEnhancedOptions *requested);
```

context — owner safe point outside execution and GC. ticket — caller-owned output integer; requested — initialized writable options. [FVM_OK](../include/flashvm/flashvm.h#L44) copied both; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) no pending request; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context, pointers or size. Outputs unchanged on failure. Nonblocking, no allocations.

## Example

```c
unsigned long ticket;
FVM_MicrophoneEnhancedOptions requested;
fvm_avm1_microphone_enhanced_init(&requested);
FVM_Result result = fvm_avm1_microphone_enhanced_take(context, &ticket, &requested);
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
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

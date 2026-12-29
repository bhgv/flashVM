# fvm_avm1_microphone_enhanced_read

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_READ.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Copy the current confirmed settings. A request still awaiting acknowledgement never changes the snapshot. No device callbacks or blocking.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_read(FVM_Context *context, FVM_Object *microphone,
    FVM_MicrophoneEnhancedOptions *out);
```

context — owner, may be executing guest code, outside GC/teardown. microphone — the active live receiver in this context, borrowed for the call. out — caller-owned initialized structure. [FVM_OK](../include/flashvm/flashvm.h#L44) on copy, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for absent adapter or noncurrent receiver, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid context/output/size; output unchanged on failure.

## Example

```c
FVM_MicrophoneEnhancedOptions options;
fvm_avm1_microphone_enhanced_init(&options);
FVM_Result result = fvm_avm1_microphone_enhanced_read(context, microphone, &options);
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
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

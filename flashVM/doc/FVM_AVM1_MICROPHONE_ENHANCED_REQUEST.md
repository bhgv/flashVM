# fvm_avm1_microphone_enhanced_request

[Русский](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.ru.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.md)

Copy a validated whole request. An identical outstanding request is coalesced; an identical confirmed setting with no outstanding request is a no-op. A changed request supersedes the older ticket. This is not a successful DSP configuration result.

Include: `flashvm/avm1_microphone.h`; link FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_request(FVM_Context *context, FVM_Object *microphone,
    const FVM_MicrophoneEnhancedOptions *requested);
```

context — owner during or between guest calls, outside GC/teardown. microphone — live current receiver; requested — caller-owned initialized struct, with supported mode and valid fields (see adapter). [FVM_OK](../include/flashvm/flashvm.h#L44) queued/no-op, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) no adapter or wrong current receiver, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid context/record/settings, [FVM_ERROR](../include/flashvm/flashvm.h#L45) if ticket sequence exhausted. No pointers retained, no device call.

## Example

```c
options.echo_path_ms = 256;
FVM_Result result = fvm_avm1_microphone_enhanced_request(context, microphone, &options);
```

[Implementation](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

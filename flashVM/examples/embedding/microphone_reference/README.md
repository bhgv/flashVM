# Microphone playback reference (C90)

[Русский](README.ru.md) · [Source](main.c) · [Microphone guide](../../../doc/AVM1_MICROPHONE.md)

This owner-thread example registers an explicitly authorized synthetic microphone,
retrieves the existing script object, requests suppression, reads the preference,
and demonstrates the optional 4 kHz mono played-audio reference and invalid
reference rejection. It mutes and revokes the grant. It has no speaker,
publisher or capture device; the submitted valid block is accepted without
an active recipient. The independent [native regression](../../../tests/microphone_echo_public.cpp)
observes actual PCM after processing with a progressive monitor.

Build with FVM_BUILD_EXAMPLES=ON/FVM_BUILD_TESTS=ON in an out-of-tree directory.

```sh
cmake --build . --target flashvm_examples_embedding_microphone_reference_main flashvm_tests_microphone_echo_public
./flashvm_examples_embedding_microphone_reference_main
ctest -R '^flashvm_tests_microphone_echo_public$' -V
```

| API | Parameters/ownership |
| --- | --- |
| [fvm_avm1_set_microphone_source](../../../doc/FVM_AVM1_SET_MICROPHONE_SOURCE.md) | Explicit grant by copied UTF-8 name; null revokes. |
| [fvm_avm1_microphone_echo_requested](../../../doc/FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md) | Copy the current script preference to host storage; not AEC capability. |
| [fvm_avm1_microphone_frame_with_reference](../../../doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md) | Borrow capture and optional played 4 kHz reference; count 0–1024. Null frame mutes. |
| [fvm_avm1_microphone_rate](../../../doc/FVM_AVM1_MICROPHONE_RATE.md) | Requested capture rate once a consumer exists. |
| [fvm_avm1_microphone_frame](../../../doc/FVM_AVM1_MICROPHONE_FRAME.md) | Existing capture-only API. |

Only the owner thread supplies PCM; the VM retains no pointer into caller-owned storage. This is not a full-duplex adaptive AEC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_echo_requested` | function | [include/flashvm/avm1_microphone.h:73](../../../include/flashvm/avm1_microphone.h#L73) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../../../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:89](../../../include/flashvm/avm1_microphone.h#L89) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:51](../../../include/flashvm/avm1_microphone.h#L51) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../../../include/flashvm/avm1_microphone.h#L27) |
<!-- source-links:end -->

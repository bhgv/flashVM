# C90 · Enhanced microphone adapter negotiation

[Русский](README.ru.md) · [API](../../../doc/AVM2_MICROPHONE_ENHANCED.md) · [main.c](main.c)

This program uses the public C API only. It creates a runtime and an owner
context, installs standard classes, then registers a test microphone name.
The Microphone.get method finds the live VM object; it is retained by the
active source until revocation. Initially reading enhanced options returns
[FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49), even though a microphone exists.

The next calls initialize a copied configuration and register the deliberately
simulated adapter (full duplex and headset). A real host would initialize its
actual DSP first. The program submits a request to change mode and echo path,
checks that the effective settings are still unchanged, takes the pending
request and acknowledges the accepted settings. An independent snapshot then
contains the confirmed mode and 256 ms path. Reject an unsuccessful physical
configuration with null effective instead. Revoke the adapter, revoke the
source, destroy the context and runtime. All calls are made in the owner thread.

Configure with FVM_BUILD_EXAMPLES=ON and FVM_BUILD_TESTS=ON. Run:

```sh
cmake --build . --target flashvm_examples_embedding_enhanced_microphone_main
ctest -V -R '^flashvm_examples_embedding_enhanced_microphone_main$'
```

Expected: PASS C90 enhanced microphone negotiation (fixture, not physical AEC).
The example deliberately contains no microphone capture, echo processor or PCM.
For real capture, feed the processed blocks through the
[frame API](../../../doc/FVM_AVM1_MICROPHONE_FRAME.md).
See the [AS3 tutorial](../../actionscript/swf12_enhanced_microphone/README.md)
for the guest side using the same operations.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
<!-- source-links:end -->

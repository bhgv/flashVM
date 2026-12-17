# fvm_avm1_set_external_host

[Русский](FVM_AVM1_SET_EXTERNAL_HOST.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_set_external_host(FVM_Context *context, FVM_AVM1ExternalHost callback, void *userdata);
```

Install the synchronous container handler in the live owner-thread context. The handler and its userdata are borrowed until replacement or destruction. Set both to null to disable the bridge. Replacing the binding releases the context's pin on previous callback registrations. The host authorizes both outbound calls and incoming names before they become callable.

Returns [FVM_OK](../include/flashvm/flashvm.h#L44) after installing the binding. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers an invalid context state or a null callback with nonnull userdata.

AS3 `flash.external.ExternalInterface` uses the same handler. A context
without a handler reports `available == false` and raises Error #2067 for
`addCallback` and `call`. The native binding has no browser element ID,
so `objectID` is null. A null AS3 callback unregisters the name after
the container accepts the request.
[AS3 binding](../src/avm2/library_connections.cpp) ·
[Round-trip fixture](../tests/fixtures/avm2/demo/Player9HostPolicyMovie.as)

[C ABI](../include/flashvm/avm1_external.h) · [Source / Исходник](../src/standard/external_interface.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
| `FVM_AVM1ExternalHost` | callback typedef | [include/flashvm/avm1_external.h:27](../include/flashvm/avm1_external.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

# fvm_avm1_enable_local_rtmp

[Русский](FVM_AVM1_ENABLE_LOCAL_RTMP.ru.md) · [NetStream](AVM1_NET_STREAM.md)

Enable direct RTMP media admission for one live context. Include
`flashvm/avm1_data.h` and link FlashVM.

```c
FVM_Result fvm_avm1_enable_local_rtmp(FVM_Context *context, FVM_Object *root);
```

Call on the owner thread. `context` is borrowed. Pass the selected local
root MovieClip as `root` after installing a
[persistent transport](FVM_AVM1_SET_RTMP_TRANSPORT.md) or the extended
request sink with [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78).
FlashVM retains the object with a native pin until replacement, disabling
or destruction of the context. Pass null to disable future admission.
Replacing the data request sink also clears the grant. Clearing or replacing
the grant closes persistent sessions. Previously accepted legacy transfers
retain their serials and ownership until delivery or script closure.

On success the function returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) without resolving a name, starting
a connection or calling a script. A null context, invalid lifecycle,
foreign or invalid MovieClip, or selecting a root before a provider is
registered returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Pin allocation errors propagate
without changing the currently selected root.

The VM accepts this path from a local root with explicit UseNetwork, for
numeric IPv4 loopback on a nonprivileged TCP port. The persistent transport
receives commands on a session ticket. The legacy provider receives
[`FVM_AVM1_DATA_RTMP_MEDIA`](../include/flashvm/avm1_data.h#L21) with [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L20) in the GET flags.
The host validates its own source provenance and can reject the request.
An accepted worker sends FLV through [`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L123) with the same
owner-thread contract as HTTP FLV. The host retains any queued target
through a native GC pin and releases it after terminal delivery or
cancellation.

[Declaration](../include/flashvm/avm1_data.h) ·
[Implementation](../src/standard/data/data_transport.cpp) ·
[Desktop example](AVM1_NET_STREAM.md#receive-from-a-local-rtmp-application)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_RTMP_MEDIA` | macro / define | [include/flashvm/avm1_data.h:21](../include/flashvm/avm1_data.h#L21) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:20](../include/flashvm/avm1_data.h#L20) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:123](../include/flashvm/avm1_data.h#L123) |
| `fvm_avm1_enable_local_rtmp` | function | [include/flashvm/avm1_data.h:87](../include/flashvm/avm1_data.h#L87) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:217](../src/core/runtime.hpp#L217) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

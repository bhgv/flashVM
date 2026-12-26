# Local file loading in SWF 10

[Русский](AVM2_SWF10_FILE_LOAD.ru.md) · [SWF 8 chooser and transfer service](AVM1_HOST_SERVICES.md) · [Tutorial](../examples/actionscript/swf10_file_load/README.md)

`flash.net.FileReference` lets a SWF request selected files without exposing filesystem paths to ActionScript. In SWF 10 the selected file can also be loaded into a managed `ByteArray`. This is a local read, not an upload or download. Both VM engines enter the same owner-thread service; the embedding application owns file selection, access policy (if any), file descriptors, transport, and background operations.

## Request lifecycle

1. Register `Event.SELECT`, `Event.OPEN`, `ProgressEvent.PROGRESS`, `Event.COMPLETE` and, for production use, `IOErrorEvent.IO_ERROR` and `SecurityErrorEvent.SECURITY_ERROR` listeners. Initiate `browse()` from application code. The host may decline it, but the standalone Linux adapter does not require a prior input gesture.
2. The host publishes the selection with [fvm_avm1_file_select](FVM_AVM1_FILE_SELECT.md). The SWF receives the display name and size; only the host sees the path. A selection from `FileReferenceList` uses the same opaque-token contract.
3. Call [load()](AVM2_FILE_REFERENCE_LOAD.md) after selection. The optional host capability is installed using [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.md). The request carries the source SWF URL and selection token, not a local path. The host resolves the selection token. The standalone Linux adapter does not compare the source identity for access.
4. Return from the request callback before delivering OPEN, PROGRESS and either a failure or [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.md). Only successful completion publishes the `ByteArray` before the COMPLETE listener executes. The VM copies exactly the selected byte count, including embedded zero bytes. The buffer starts with position zero and AMF3 object encoding.
5. The script can use [data](AVM2_FILE_REFERENCE_DATA.md) as a normal managed buffer. A subsequent accepted browse, download or load clears the previous property; any independently retained reference to the old buffer remains valid. `cancel()` retires the outstanding serial. An old completion cannot overwrite a newer operation or call its listeners.

## Availability and limits

The `load` and `data` members are admitted only from SWF 10 or later. Legacy AS1/AS2 and SWF 9 file transfers remain on the existing API. The old setter does not opt into local loading. The VM limits the selected size to its ByteArray budget (configured memory limit or default SWF limit, capped at uint32); the host may set a smaller limit. A host reads the selected file, checks the byte count, and reports I/O or host-policy errors; the VM does not open files itself. The [Linux chooser](LINUX_FILE_REFERENCE_LOAD.md) uses SWF by default and supports local reads without an HTTP provider. Local [FileReference.save](LINUX_FILE_REFERENCE_SAVE.md) is available separately. Direct paths and AIR filesystem APIs are further work.

## Implementation

- [VM lifecycle](../src/standard/file_reference_state.cpp), [AS3 bindings and completion](../src/avm2/library_files.cpp), [member admission](../src/avm2/library_services.cpp), [bounded ByteArray storage](../src/avm2/byte_array_storage.cpp).
- [Host C ABI](../include/flashvm/avm1_file_reference.h), [deterministic host test](../tests/avm2_file_load.inc), [SWF 9 gate](../tests/fixtures/avm2/swf9_spatial_gate/FileReferenceLoadGateMovie.as).
- [R08 roadmap](SWF13_3D_ROADMAP.md) and [progress](SWF13_3D_PROGRESS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:151](../include/flashvm/avm1_file_reference.h#L151) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../include/flashvm/avm1_file_reference.h#L107) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
<!-- source-links:end -->

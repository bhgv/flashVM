# fvm_avm1_set_shared_object_storage

[Русский](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.ru.md) · [Local SharedObject](AVM1_SHARED_OBJECT.md)

Register the storage callback for local SharedObject files. Include
`flashvm/avm1_shared_object.h` and link FlashVM. The store passes the complete
SOL bytes through. AVM1 opens AMF0 records. AS3 also opens AMF3 records and
selects the format for each save through `SharedObject.objectEncoding`.

This registration uses historical FlashVM reference numbering for AMF0. To open files
with known Adobe numbering, use [fvm_avm1_set_shared_object_storage_ex](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.md).

```c
FVM_Result fvm_avm1_set_shared_object_storage(FVM_Context *context,
                                              FVM_AVM1SharedObjectStorage storage,
                                              void *userdata);
```

`context` is the live context on its owner thread. Supply `storage` before
scripts open local objects. The callback gets a borrowed
[`FVM_AVM1SharedObjectRequest`](../include/flashvm/avm1_shared_object.h#L28) and `userdata`. `struct_size` declares its
native layout. `key` and `key_size` identify a record as opaque bytes.
Encode the key before using it as a filename.

| Operation | Callback result and fields |
| --- | --- |
| [`FVM_AVM1_SHARED_READ`](../include/flashvm/avm1_shared_object.h#L13) | Return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) for an absent record. On success call `receive` once with the complete SOL and `receive_userdata`, then return its result. The sink copies the bytes. |
| [`FVM_AVM1_SHARED_WRITE`](../include/flashvm/avm1_shared_object.h#L14) | Atomically replace the file using the borrowed `bytes` and `size`. `reserve` is the requested minimum available space in bytes. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) only after successful replacement. |
| [`FVM_AVM1_SHARED_REMOVE`](../include/flashvm/avm1_shared_object.h#L15) | Remove the record. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) for removal or [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) if it is already absent. |

The buffer limit is [`FVM_AVM1_SHARED_MAX_BYTES`](../include/flashvm/avm1_shared_object.h#L16). The callback runs
synchronously on the owner thread, including when a changed record is
saved during context destruction. Keep it independent of VM execution and
keep `userdata` alive through destruction. The VM never retains a provider
buffer. Both null arguments select session-only data.

Registration returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) or [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an invalid
context, a null callback with nonnull userdata, or a context with existing
SharedObject entries. Later storage failures make `flush()` return false
or prevent a record from opening. The desktop provider shows how to write
a temporary SOL and replace the old record only after the file closes.

[Declaration](../include/flashvm/avm1_shared_object.h) · [Desktop provider](../frontend/common/local_shared.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_shared_object_storage` | function | [include/flashvm/avm1_shared_object.h:53](../include/flashvm/avm1_shared_object.h#L53) |
| `fvm_avm1_set_shared_object_storage_ex` | function | [include/flashvm/avm1_shared_object.h:60](../include/flashvm/avm1_shared_object.h#L60) |
| `FVM_AVM1_SHARED_MAX_BYTES` | macro / define | [include/flashvm/avm1_shared_object.h:16](../include/flashvm/avm1_shared_object.h#L16) |
| `FVM_AVM1_SHARED_READ` | macro / define | [include/flashvm/avm1_shared_object.h:13](../include/flashvm/avm1_shared_object.h#L13) |
| `FVM_AVM1_SHARED_REMOVE` | macro / define | [include/flashvm/avm1_shared_object.h:15](../include/flashvm/avm1_shared_object.h#L15) |
| `FVM_AVM1_SHARED_WRITE` | macro / define | [include/flashvm/avm1_shared_object.h:14](../include/flashvm/avm1_shared_object.h#L14) |
| `FVM_AVM1SharedObjectRequest` | struct | [include/flashvm/avm1_shared_object.h:28](../include/flashvm/avm1_shared_object.h#L28) |
| `FVM_AVM1SharedObjectStorage` | callback typedef | [include/flashvm/avm1_shared_object.h:46](../include/flashvm/avm1_shared_object.h#L46) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

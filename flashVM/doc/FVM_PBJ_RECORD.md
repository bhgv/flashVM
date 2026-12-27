# fvm_pbj_record

[Русский](FVM_PBJ_RECORD.ru.md) · [PBJ decoder](PBJ_RECORDS.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm. C90 / C++98; since 0.2584.

```c
FVM_Result fvm_pbj_record(const FVM_Pbj *program, size_t index,
                         FVM_PbjRecord *out);
```

Copy the directory entry for a record, not its payload. The caller must keep program alive while using the view.

| Parameter | Meaning |
| --- | --- |
| program | Live immutable handle from [fvm_pbj_open](FVM_PBJ_OPEN.md), borrowed for call and lifetime of view. |
| index | Zero-based record index, below [fvm_pbj_record_count](FVM_PBJ_RECORD_COUNT.md). |
| out | Required writable [FVM_PbjRecord](../include/flashvm/pbj.h#L48). On success offset and size count bytes, opcode is the wire code, bytes includes opcode; name and name_size form an optional raw byte view (not necessarily NUL-terminated), owner_record is the most recent parameter index for metadata or [FVM_PBJ_NO_OWNER](../include/flashvm/pbj.h#L19). |

**Result:** [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL program/out, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for out-of-range index. Output unchanged on errors. No allocations or callbacks; concurrent reads allowed until owner destruction. Do not free, mutate or dereference borrowed pointers after [fvm_pbj_close](FVM_PBJ_CLOSE.md). See [example](../examples/embedding/pbj_records/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `FVM_PBJ_NO_OWNER` | macro / define | [include/flashvm/pbj.h:19](../include/flashvm/pbj.h#L19) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../include/flashvm/pbj.h#L140) |
| `FVM_PbjRecord` | struct | [include/flashvm/pbj.h:48](../include/flashvm/pbj.h#L48) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

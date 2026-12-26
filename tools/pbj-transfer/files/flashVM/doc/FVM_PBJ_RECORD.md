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
| out | Required writable FVM_PbjRecord. On success offset and size count bytes, opcode is the wire code, bytes includes opcode; name and name_size form an optional raw byte view (not necessarily NUL-terminated), owner_record is the most recent parameter index for metadata or FVM_PBJ_NO_OWNER. |

**Result:** FVM_OK, FVM_INVALID_ARGUMENT for NULL program/out, FVM_NOT_FOUND for out-of-range index. Output unchanged on errors. No allocations or callbacks; concurrent reads allowed until owner destruction. Do not free, mutate or dereference borrowed pointers after [fvm_pbj_close](FVM_PBJ_CLOSE.md). See [example](../examples/embedding/pbj_records/README.md).

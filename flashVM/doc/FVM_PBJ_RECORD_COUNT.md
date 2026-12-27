# fvm_pbj_record_count

[Русский](FVM_PBJ_RECORD_COUNT.ru.md) · [PBJ decoder](PBJ_RECORDS.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm. C90 / C++98; since 0.2584.

```c
size_t fvm_pbj_record_count(const FVM_Pbj *program);
```

Read the number of complete records in a live program returned by [fvm_pbj_open](FVM_PBJ_OPEN.md). **program:** borrowed immutable handle, valid throughout the call; NULL returns zero. **Result:** count in records (not bytes or instructions). Read-only and allocation-free, no blocking I/O, safe for concurrent readers while destruction is excluded. No retained reference or ownership transfer.

Iterate indices from zero up to but excluding this count and query each with [fvm_pbj_record](FVM_PBJ_RECORD.md). See the [tutorial](../examples/embedding/pbj_records/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../include/flashvm/pbj.h#L140) |
<!-- source-links:end -->

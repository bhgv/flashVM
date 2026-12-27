# fvm_pbj_parameter_info

[Русский](FVM_PBJ_PARAMETER_INFO.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program,
                                 size_t record_index,
                                 FVM_PbjParameterInfo *out);
```

Read one live directory declaration as [FVM_PbjParameterInfo](../include/flashvm/pbj_info.h#L60). **program:** borrowed live immutable handle from [fvm_pbj_open](FVM_PBJ_OPEN.md). **record_index:** zero-based directory index, not public AS parameter index. **out:** required separate writable storage. Returns [FVM_OK](../include/flashvm/flashvm.h#L44) for a register or texture, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for a different record or absent index, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL program/out. Out unchanged on failure. The register type, bank and mask retain wire semantics, not an executable validity guarantee. Name bytes borrow program storage until close; numeric values are copied. No allocation, I/O, callback or VM/GC roots; parallel reads allowed while owner lives.

Register kind is normalized: wire byte 2 is [FVM_PBJ_PARAMETER_OUTPUT](../include/flashvm/pbj_info.h#L48), every other byte is [FVM_PBJ_PARAMETER_INPUT](../include/flashvm/pbj_info.h#L47). Textures are distinguished by opcode, not qualifier value. Recover the exact wire byte using [fvm_pbj_record](FVM_PBJ_RECORD.md); [fvm_pbj_last_output](FVM_PBJ_LAST_OUTPUT.md) selects the last declared output.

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
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
| `FVM_PBJ_PARAMETER_INPUT` | enum constant | [include/flashvm/pbj_info.h:47](../include/flashvm/pbj_info.h#L47) |
| `FVM_PBJ_PARAMETER_OUTPUT` | enum constant | [include/flashvm/pbj_info.h:48](../include/flashvm/pbj_info.h#L48) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `FVM_PbjParameterInfo` | struct | [include/flashvm/pbj_info.h:60](../include/flashvm/pbj_info.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->

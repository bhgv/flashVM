# fvm_pbj_metadata_info

[Русский](FVM_PBJ_METADATA_INFO.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program,
                                size_t record_index,
                                FVM_PbjMetadataInfo *out);
```

Read one metadata record by zero-based record_index of borrowed live program. **out:** required separate writable [FVM_PbjMetadataInfo](../include/flashvm/pbj_info.h#L102). On [FVM_OK](../include/flashvm/flashvm.h#L44), owner_record identifies its declaration or [FVM_PBJ_NO_OWNER](../include/flashvm/pbj.h#L19); key is a counted borrowed byte view. type selects the active union member: float_bits for float/matrix, integers for int/bool, string for string. cell_count is numeric cells (zero for string). Float bits and signed integers are copied, key/text borrowed until directory close. Return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for other/absent records, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL arguments or invalid payload extent, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for an unknown type. Out unchanged on failure. No allocation, callback, I/O, or shared mutable state. No AS coercion/default-value policy.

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
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `FVM_PBJ_NO_OWNER` | macro / define | [include/flashvm/pbj.h:19](../include/flashvm/pbj.h#L19) |
| `FVM_PbjMetadataInfo` | struct | [include/flashvm/pbj_info.h:102](../include/flashvm/pbj_info.h#L102) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->

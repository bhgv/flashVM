# fvm_pbj_metadata_info

[Русский](FVM_PBJ_METADATA_INFO.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program,
                                size_t record_index,
                                FVM_PbjMetadataInfo *out);
```

Read one metadata record by zero-based record_index of borrowed live program. **out:** required separate writable FVM_PbjMetadataInfo. On FVM_OK, owner_record identifies its declaration or FVM_PBJ_NO_OWNER; key is a counted borrowed byte view. type selects the active union member: float_bits for float/matrix, integers for int/bool, string for string. cell_count is numeric cells (zero for string). Float bits and signed integers are copied, key/text borrowed until directory close. Return FVM_NOT_FOUND for other/absent records, FVM_INVALID_ARGUMENT for NULL arguments or invalid payload extent, FVM_UNSUPPORTED for an unknown type. Out unchanged on failure. No allocation, callback, I/O, or shared mutable state. No AS coercion/default-value policy.

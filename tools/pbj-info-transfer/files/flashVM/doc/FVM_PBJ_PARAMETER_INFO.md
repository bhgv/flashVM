# fvm_pbj_parameter_info

[Русский](FVM_PBJ_PARAMETER_INFO.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program,
                                 size_t record_index,
                                 FVM_PbjParameterInfo *out);
```

Read one live directory declaration as FVM_PbjParameterInfo. **program:** borrowed live immutable handle from [fvm_pbj_open](FVM_PBJ_OPEN.md). **record_index:** zero-based directory index, not public AS parameter index. **out:** required separate writable storage. Returns FVM_OK for a register or texture, FVM_NOT_FOUND for a different record or absent index, FVM_INVALID_ARGUMENT for NULL program/out. Out unchanged on failure. The register type, bank and mask retain wire semantics, not an executable validity guarantee. Name bytes borrow program storage until close; numeric values are copied. No allocation, I/O, callback or VM/GC roots; parallel reads allowed while owner lives.

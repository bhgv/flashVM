# fvm_pbj_binary32_number

[Русский](FVM_PBJ_BINARY32_NUMBER.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out);
```

Decode exact finite binary32 bits (0 to 0xffffffff) into a binary double with enough precision/range to represent the smallest subnormal and largest finite binary32. **bits:** raw wire word, not a cast float. **out:** required writable double. FVM_OK publishes the finite value; FVM_INVALID_ARGUMENT for NULL or bits exceeding 32 bits; FVM_UNSUPPORTED for NaN, infinity, or unsuitable host. Output unchanged on error. No allocation or I/O, no shared state. Raw NaN/Inf words remain available through [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.md); this is not an AS numerical coercion helper.

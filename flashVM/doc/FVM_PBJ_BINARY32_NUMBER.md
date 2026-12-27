# fvm_pbj_binary32_number

[Русский](FVM_PBJ_BINARY32_NUMBER.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out);
```

Decode exact finite binary32 bits (0 to 0xffffffff) into a binary double with enough precision/range to represent the smallest subnormal and largest finite binary32. **bits:** raw wire word, not a cast float. **out:** required writable double. [FVM_OK](../include/flashvm/flashvm.h#L44) publishes the finite value; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL or bits exceeding 32 bits; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for NaN, infinity, or unsuitable host. Output unchanged on error. No allocation or I/O, no shared state. Raw NaN/Inf words remain available through [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.md); this is not an AS numerical coercion helper.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->

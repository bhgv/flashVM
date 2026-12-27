# fvm_pbj_type_name

[Русский](FVM_PBJ_TYPE_NAME.ru.md) · [PBJ metadata](PBJ_INFO.md) · [Tutorial](../examples/embedding/pbj_info/README.md)

Header: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Library: flashvm. C90 / C++98; since 0.2586.

```c
const char *fvm_pbj_type_name(FVM_PbjType type);
```

Return constant zero-terminated type name for type. Known names are float, float2/3/4, matrix2x2/3x3/4x4, int/int2/3/4, bool/bool2/3/4 and string (metadata only). NONE/unknown returns NULL. The result is statically owned, never modify or free it. No allocation, I/O or synchronization; concurrent calls are independent.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_type_name` | function | [include/flashvm/pbj_info.h:150](../include/flashvm/pbj_info.h#L150) |
| `FVM_PbjType` | enum | [include/flashvm/pbj_info.h:22](../include/flashvm/pbj_info.h#L22) |
<!-- source-links:end -->

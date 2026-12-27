# fvm_pbj_texture_sample

[Русский](FVM_PBJ_TEXTURE_SAMPLE.ru.md) · [Guide](PBJ_TEXTURE.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_texture.h](../include/flashvm/pbj_texture.h).

Sample a counted view at x, y. Specify nearest or linear, clamp or zero boundary and exact result count. Invalid shape or coordinate yields [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); an accessed nonfinite cell yields [FVM_ERROR](../include/flashvm/flashvm.h#L45). Result unchanged on failure.

[Source](../src/capi/pbj_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_texture_sample` | function | [include/flashvm/pbj_texture.h:54](../include/flashvm/pbj_texture.h#L54) |
<!-- source-links:end -->

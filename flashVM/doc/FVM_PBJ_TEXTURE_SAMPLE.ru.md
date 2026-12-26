# fvm_pbj_texture_sample

[English](FVM_PBJ_TEXTURE_SAMPLE.md) · [Руководство](PBJ_TEXTURE.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_texture.h](../include/flashvm/pbj_texture.h).

Выборка представления с длиной в x, y. Указать nearest либо linear, границу clamp либо zero и точную длину результата. Неверные форма или координата дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); прочитанная неконечная ячейка даёт [FVM_ERROR](../include/flashvm/flashvm.h#L45). При ошибке результат неизменен.

[Исходник](../src/capi/pbj_texture.c).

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

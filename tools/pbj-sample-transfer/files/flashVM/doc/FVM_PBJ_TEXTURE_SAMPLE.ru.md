# fvm_pbj_texture_sample

[English](FVM_PBJ_TEXTURE_SAMPLE.md) · [Руководство](PBJ_TEXTURE.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_texture.h](../include/flashvm/pbj_texture.h).

Выборка представления с длиной в x, y. Указать nearest либо linear, границу clamp либо zero и точную длину результата. Неверные форма или координата дают FVM_INVALID_ARGUMENT; прочитанная неконечная ячейка даёт FVM_ERROR. При ошибке результат неизменен.

[Исходник](../src/capi/pbj_texture.c).

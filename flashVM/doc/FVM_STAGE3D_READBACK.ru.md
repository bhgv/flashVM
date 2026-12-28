# fvm_stage3d_readback

[English](FVM_STAGE3D_READBACK.md) · [Архитектура Stage3D](AVM2_STAGE3D.ru.md) · [Учебный пример](../examples/actionscript/swf13_stage3d/README.ru.md)

Скопировать последние показанные пиксели программной плоскости без выдачи графического устройства.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity);
```

Библиотека: flashvm.

## Параметры и время жизни

- context: заимствованный живой контекст VM; ограничения владельца и жизненного цикла как у [fvm_stage3d_info](FVM_STAGE3D_INFO.ru.md).
- index: от нуля до числа настроенных плоскостей минус один; см. [настройку](FVM_STAGE3D_CONFIGURE.ru.md).
- pixels: ненулевая записываемая память вызывающего.
- capacity: байты, не менее width*height*4, вычисленных по текущей info. Записывает ровно это изображение плотным RGBA8 сверху вниз с прямой альфой.

Указатели не удерживаются. Последний clear не меняет readback до present.
Начальная настроенная front-поверхность прозрачна. Вызов не создаёт устройство и не входит в гостевой код.

## Результаты

- [FVM_OK](../include/flashvm/flashvm.h#L44): пиксели скопированы.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): нет живого контекста.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): недопустимые аргументы, малая capacity или запрещённая фаза жизненного цикла.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45): устройство не настроено или потеряно.

При ошибке память назначения сохраняется согласно договору текущего CPU-провайдера.

## Пример

Для контекста, уже настроенного на 4 × 3 пикселя:

```c
unsigned char rgba[4 * 3 * 4];
FVM_Result status = fvm_stage3d_readback(context, 0, rgba, sizeof(rgba));
if (status == FVM_OK)
{
    /* rgba[0..3] — верхний левый показанный пиксель. */
}
```

[Readback нативного устройства](FVM_GRAPHICS_DEVICE_READBACK.ru.md) · [Реализация](../src/capi/stage3d_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_readback` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->

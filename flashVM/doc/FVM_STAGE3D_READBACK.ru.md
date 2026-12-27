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
- index: ноль (текущая единственная плоскость).
- pixels: ненулевая записываемая память вызывающего.
- capacity: байты, не менее width*height*4, вычисленных по текущей info. Записывает ровно это изображение плотным RGBA8 сверху вниз с прямой альфой.

Указатели не удерживаются. Последний clear не меняет readback до present.
Начальная настроенная front-поверхность прозрачна. Вызов не создаёт устройство и не входит в гостевой код.

## Результаты

- FVM_OK: пиксели скопированы.
- FVM_NOT_FOUND: нет живого контекста.
- FVM_INVALID_ARGUMENT: недопустимые аргументы, малая capacity или запрещённая фаза жизненного цикла.
- FVM_ERROR: устройство не настроено или потеряно.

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

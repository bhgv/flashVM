# fvm_stage3d_info

[English](FVM_STAGE3D_INFO.md) · [Архитектура Stage3D](AVM2_STAGE3D.ru.md) · [Учебный пример](../examples/actionscript/swf13_stage3d/README.ru.md)

Скопировать логическое состояние живого устройства Stage3D без выдачи нативного указателя.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out);
```

Библиотека: flashvm.

## Параметры и время жизни

- context: заимствованный живой контекст VM, только из потока владельца вне выполнения скрипта, callback вывода, импорта и GC.
- index: ноль для текущей реализации с одной плоскостью; остальные значения недопустимы.
- out: записываемая структура с struct_size равным sizeof(*out). При успехе получает ширину/высоту в пикселях (ноль до настройки), логические байты, число буферов, флаг потери и номер показа. Владение не передаётся.

Вызов не создаёт Stage или контекст и не выполняет ActionScript. Состояние может измениться при следующем вызове владельца; снимок не является разрешением или идентификатором устройства.

## Результаты

- FVM_OK: снимок скопирован.
- FVM_NOT_FOUND: нет живого контекста (до создания, после dispose или замены).
- FVM_INVALID_ARGUMENT: недопустимы контекст, индекс, результат, размер или фаза жизненного цикла. При ошибке out сохраняется.

## Пример

```c
FVM_GraphicsDeviceInfo info;
info.struct_size = sizeof(info);
if (fvm_stage3d_info(context, 0, &info) == FVM_OK && info.width)
{
    /* Проверить размеры и выделить буфер readback. */
}
```

[Readback](FVM_STAGE3D_READBACK.ru.md) · [Информация устройства](FVM_GRAPHICS_DEVICE_INFO.ru.md) · [Реализация](../src/capi/stage3d_c.cpp).

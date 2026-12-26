# fvm_scene3d_clip_copy_transform

[English](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) · [DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) · [Урок C89](../examples/embedding/scene3d_copy/README.ru.md)

## Атомарное копирование локального Transform

Копирует локальную матрицу, пространственную позу, состояние заданных скалярных масштабов/углов и цвет источника в назначение. Если источник 2D, цель получает affine и теряет прежнюю пространственную позу. Если источник 3D, цель получает отдельную матрицу с теми же коэффициентами, а не ссылку на Matrix3D источника. Для прежнего вывода синхронизируется XY. Камера цели, её родитель, дети, имя и таймлайн не изменяются.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_copy_transform(FVM_Context *context,
                                         FVM_Object *destination,
                                         FVM_Object *source);
```

[Объявление](../include/flashvm/scene3d.h#L183) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L296) · [Общий откат](../src/standard/transform_transaction.hpp).

Библиотека FlashVM, с 0.2515, ABI C89. Нативный код C++98; GPU не нужен.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст VM, поток-владелец. |
| destination | Удерживаемый нативный клип/Stage данного контекста, не прототип класса. |
| source | Удерживаемый нативный клип/Stage того же контекста, не прототип класса. При совпадении указателей — no-op. |

## Результат и ошибки

- `FVM_OK` — все параметры опубликованы; при обычном копировании запрошен вывод.
- `FVM_INVALID_ARGUMENT` — неверный, чужой объект, прототип или неверное числовое состояние.
- `FVM_OUT_OF_MEMORY` — отказ выделения копий/управляемых объектов.
- Прочие ошибки чтения исходной геометрии, включая `FVM_EXCEPTION`, передаются вызывающему.

Отказ сохраняет обе карты свойств назначения и старую обратную ссылку Matrix3D. Явные побочные эффекты callback чтения источника происходят **до** транзакции и не отменяются. Нет гостевого callback после открытия транзакции.

## Владение, потоки и время жизни

Код удерживает оба объекта в GC и использует нативный барьер. Вызывающий сохраняет живые ссылки до возврата; чтобы хранить их через сборку мусора, нужны обычные корни/pin. Цвет и матрица копируются. Состояние знаковых масштабов и углов 3D сохраняется; прежняя матрица цели становится независимой лишь после успеха. При копировании себя ничего не меняется, в том числе идентичность матрицы и запрос вывода.

## Пример

```c
/* Both clips are retained in the same context. / Оба клипа удерживаются. */
fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 80);
if (fvm_scene3d_clip_copy_transform(context, destination, source) == FVM_OK)
{
    /* destination now has its own spatial pose. / У цели своя поза. */
}
```

Полный пример с проверками — [main.c](../examples/embedding/scene3d_copy/main.c).

## Ограничения

Не применяет перспективу к пикселям, не меняет цвет предков/потомков. Сохранение локальной камеры назначения — явно выбранное поведение текущей реализации; полная совместимость Flash этого края пока не подтверждена. Прежняя [афинная операция](../include/flashvm/execution.h) `fvm_exec_clip_copy_transform` остаётся доступной AVM1/SWF 9.

## См. также

[set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) · [get_matrix3d](FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) · [камера](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md).

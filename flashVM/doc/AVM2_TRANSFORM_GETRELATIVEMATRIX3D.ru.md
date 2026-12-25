# Transform.getRelativeMatrix3D

[English](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)

## Синтаксис и доступность

```actionscript
import flash.display.DisplayObject;
import flash.geom.Matrix3D;

public function getRelativeMatrix3D(relativeTo:DisplayObject):Matrix3D
```

Профиль SWF 10, FlashVM 0.2509. До SWF 10 метод не виден; попытка
динамического вызова даёт ReferenceError #1069. Арность связанной функции: 1.

## Параметры и результат

relativeTo — ненулевой DisplayObject в том же контексте. Результат —
независимая Matrix3D, переводящая локальные координаты получателя в локальные
координаты relativeTo без проекции камеры. Используются живые цепочки
родителей, включая смещения содержимого scrollRect. Если у источника
и его предков нет явной пространственной позы, возвращается null.

## Ошибки и ограничения

Один обязательный аргумент; неверное число — ArgumentError #1063, неверный
тип — TypeError #1034, null — TypeError #2007, вырожденная цель или неверная
матрица — ArgumentError #2004. Ошибки вычисления/выделения могут передаваться
из C API. Возвращаемый объект принадлежит текущему контексту и GC; сам метод
не изменяет обе позы, но чтение affine может вызвать код скрипта; живой граф
не замораживается. Только поток-владелец, без ожидания графического устройства.
Точные правила разных Stage и Loader, scrollRect оригинального Player,
перспективная отрисовка и эталон всей семантики ещё не проверены.

## Пример

```actionscript
var relative:Matrix3D = item.transform.getRelativeMatrix3D(this);
if (relative != null)
{
    trace(relative.position);
}
```

```text
Vector3D(55, 27, 100)
```

[C ABI](FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) · [Адаптер](../src/avm2/transform_spatial.cpp#L141)

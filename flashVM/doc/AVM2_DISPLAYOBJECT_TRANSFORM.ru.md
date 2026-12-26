# DisplayObject.transform

[English](AVM2_DISPLAYOBJECT_TRANSFORM.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок AS3](../examples/actionscript/swf10_spatial_copy/README.ru.md)

## Синтаксис и доступность

```actionscript
import flash.geom.Transform;

var t:Transform = source.transform;
destination.transform = t;
```

Свойство было доступно в SWF 9; с 0.2515 присваивание в SWF 10 использует пространственную транзакцию. Старый SWF 9 сохраняет прежний путь копирования 2D-матрицы и цвета. Stage отклоняет присваивание всего свойства transform через старую политику Stage; чтение его Transform доступно.

## Контракт

| Действие | Результат в SWF 10 |
|---|---|
| Чтение transform | Нативная обёртка, связанная с данным DisplayObject. |
| Присвоить Transform 2D-источника | Скопировать локальную affine и цвет; отсоединить пространственную матрицу цели. |
| Присвоить Transform 3D-источника | Скопировать коэффициенты и состояние скалярных свойств в независимую Matrix3D; скопировать локальный цвет. |
| Присвоить собственный Transform | No-op, как для уже привязанной Matrix3D. |

Дети, родитель, таймлайн, имя и явно заданная камера назначения не заменяются. Изменения старой Matrix3D назначения или Matrix3D источника после копии не меняют новую позу цели. Одновременная привязка одного Matrix3D к двум DisplayObject не используется. При текущей политике камеры её копировать отдельно через [perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md).

## Ошибки, владение и исполнение

Нулевой Transform запрещён (#2007). Тип должен быть Transform из данного VM-контекста. Ошибки выделения памяти/чтения геометрии не оставляют частично записанную позу или цвет; побочные эффекты вызываемых геттеров до транзакции остаются. Оба движка вызывают общий [C89 ABI](FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md). Вызов синхронный в потоке-владельце, GPU не нужен. Все AS3-объекты управляются GC.

[Адаптер](../src/avm2/display_transform.cpp) · [Транзакция](../src/capi/scene3d_clip_binding.cpp).

## Проверяемый пример

```actionscript
source.z = 80;
destination.transform = source.transform;
trace(destination.z, destination.transform.matrix3D !== source.transform.matrix3D);
source.z = 160;
trace(destination.z);
```

Ожидается `80 true`, затем `80`. Полный исполняемый [урок](../examples/actionscript/swf10_spatial_copy/README.ru.md) показывает также цвет, отсоединение и 2D-копирование.

## Пределы

Пиксельный вывод пока использует прежний affine-путь. Точное копирование камеры, все крайние случаи Flash, границы и попадания с перспективой требуют дальнейшей проверки. Сравнение Copy2D/Copy3D не является приёмкой всего внешнего теста geom_transform.

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.

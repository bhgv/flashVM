# Запросы координат DisplayObject в пространственном дереве

[English](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) · [C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) · [Урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md)

## Синтаксис и выходы

| Метод | Аргумент → результат | Версии |
|---|---|---|
| localToGlobal(point:Point):Point | Локальная плоскость z=0 → пиксели сцены | SWF 9; пространственный путь SWF 10 с 0.2516 |
| globalToLocal(point:Point):Point | Пиксель сцены → пересечение локальной плоскости | То же |
| local3DToGlobal(point3d:Vector3D):Point | Локальные xyz → пиксель сцены; w игнорируется | SWF 10 |
| globalToLocal3D(point:Point):Vector3D | Пиксель сцены → локальные xyz, z=0 и w=0 | SWF 10 |

Каждый возвращает новое управляемое значение. Метод не меняет вход, не переводит клип в 3D и не создаёт живую Matrix3D. null — TypeError #2007; проверка типов и числа параметров использует прежние механизмы приведения и ArgumentError. SWF 9 не предоставляет имён новых методов. Чтение, динамический вызов и привязанная функция проходят через общую версионную проверку.

## Геометрия

Мировая матрица вычисляется по нативным позам и affine со смещениями scrollRect. Камера клипа или ближайшего предка задаёт угол и точку схода в пикселях сцены. Для мировой точки (X,Y,Z) с однородной W=1:

```text
depth = 1 + Z / f
screen_x = (X + center_x * Z / f) / depth
screen_y = (Y + center_y * Z / f) / depth
```

Обратные запросы пересекают луч с локальной плоскостью z=0; восстановить произвольную исходную глубину по одному пикселю невозможно. Точка в глазу/за ним или вырожденное пересечение пока возвращают NaN в x и y. Без позы во всей цепочке и с z=0 используется прежний double affine-путь, в том числе SWF 9; ненулевая z у Vector3D может запросить проекцию и для 2D-дерева.

[Нативный адаптер](../src/avm2/display_geometry.cpp#L102) · [Снимок C](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) · [Математика](../src/avm2/scene3d_math.cpp).

## Пример

Дочерний клип в (220,270) у родителя с z=250, фокусом 250 и центром камеры (100,150) проецирует локальную точку (40,-20) в (180,200). Обратный запрос возвращает (40,-20). См. [регрессию](../tests/fixtures/avm2/swf10/SpatialPointMovie.as) и [урок](../examples/actionscript/swf10_spatial_points/README.ru.md).

## Ограничения

Реализация использует документированный [интерфейс DisplayObject](https://airsdk.dev/reference/actionscript/3.0/flash/display/DisplayObject.html) и [систему координат центра проекции](https://airsdk.dev/reference/actionscript/3.0/flash/geom/PerspectiveProjection.html). Независимые числовые трассы Flash для произвольных 3D-запросов, отдельных камер и неопределённых пересечений ещё нужны. Поддерживается геометрия запросов; перспективная отрисовка, отсечение, границы, маски и hit testing — отдельная работа.

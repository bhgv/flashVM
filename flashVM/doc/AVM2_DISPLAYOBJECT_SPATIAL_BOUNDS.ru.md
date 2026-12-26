# DisplayObject: пространственные границы

[English](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) · [Урок AS3](../examples/actionscript/swf10_spatial_bounds/README.ru.md)

## Методы

| Метод | Поведение в SWF 10+ |
|---|---|
| getBounds(stage) | Границы сцены с локальной толщиной обводки. |
| getRect(stage) | То же без толщины обводки. |
| hitTestPoint(x, y, false) | Проверка точки в границах сцены. |
| hitTestObject(other) | Пересечение двух отдельно вычисленных AABB сцены. |
| hitTestPoint(x, y, true) | Отдельная проверка формы. |

Все сложные операции границ сцены используют один C ABI для интерпретатора, JIT и хоста. Плоские цепочки сохраняют прежние double-вычисления, SWF9 и AVM1 не переключаются на новый пространственный путь. getBounds(this), getRect(this) и произвольная target-система координат пока используют старый путь.

Пустая/скрытая область даёт нулевой прямоугольник и не попадает в hitTestPoint. Пересечение плоскости глаза пока является отказом запроса; политика у границы глаза требует сравнения с Player. Кривые, масштабирование обводок и видимый растр не подтверждены как точные.

[C API](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) · [Проверка формы](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) · [Тест AS3](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as)

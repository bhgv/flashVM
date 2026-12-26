# Пространственные масштабы и повороты DisplayObject

[English](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Исполняемый урок AS3](../examples/actionscript/swf10_spatial_basis/README.ru.md)

## Синтаксис и версии

```actionscript
public function get scaleZ():Number
public function set scaleZ(value:Number):void
public function get rotationX():Number
public function set rotationX(value:Number):void
public function get rotationY():Number
public function set rotationY(value:Number):void
public function get rotationZ():Number
public function set rotationZ(value:Number):void
```

SWF 10, FlashVM 0.2513. Четыре новых свойства фиксированы и неперечисляемы; вызывающий SWF 9 их не видит. Прежние scaleX, scaleY и rotation используют реализацию 2D при отсутствии локальной позы. В SWF 10 rotationZ — псевдоним rotation; для 2D-клипа чтение scaleZ даёт 1, rotationX/Y — 0. Запись scaleZ, rotationX или rotationY переводит локальную affine в 3D даже при задании значения по умолчанию. Запись новых свойств Stage вызывает IllegalOperationError #2071.

## Значения и локальная матрица

Масштабы — множители со знаком (1 = 100%); углы в градусах нормируются до [-180,180]. Запись сохраняет идентичность живой Matrix3D и синхронизирует непроецированную affine XY. Масштаб изменяет только один пространственный столбец; поворот применяет произведение Эйлера Rz*Ry*Rx к сохранённым масштабированным локальным направлениям. Обе операции сохраняют перенос и четвёртую строку. Нулевой масштаб сохраняет направление для восстановления. Исходная матрица канонически раскладывается по правому ортогональному базису в порядке X/Y/Z; нечётное отражение относится к Z, масштабами со знаком служат длины столбцов, направления сдвига осей сохраняются. При совпадении осей углы исходной матрицы переносят Z в X. Заданные скалярные углы и масштабы независимы до внешнего изменения линейных коэффициентов. Правка только переноса сохраняет это состояние. Клон содержит независимые числовые коэффициенты, но не скрытое состояние скалярных свойств.

Это текущий детерминированный числовой контракт FlashVM; точное поведение Flash Player при произвольном сдвиге, вырожденных матрицах, переводе в 3D при значениях по умолчанию, неконечных аргументах и углах вблизи совпадения осей пока не установлено. NaN, бесконечность и непредставимые пространственные коэффициенты вызывают ArgumentError #2004 без изменения предыдущего состояния. Преобразование в Number выполняется до транзакции.

## Пример

```actionscript
clip.scaleZ = 1;
var live:Matrix3D = clip.transform.matrix3D;
clip.scaleX = -2;
clip.scaleX = 0;
clip.rotationY = 90;
clip.scaleX = -2;
trace(clip.transform.matrix3D === live, clip.scaleX, clip.rotationY);
```

```text
true -2 90
```

- [Чтение масштаба C ABI](FVM_SCENE3D_CLIP_GET_SCALE.ru.md)
- [Запись масштаба C ABI](FVM_SCENE3D_CLIP_SET_SCALE.ru.md)
- [Чтение поворота C ABI](FVM_SCENE3D_CLIP_GET_ROTATION.ru.md)
- [Запись поворота C ABI](FVM_SCENE3D_CLIP_SET_ROTATION.ru.md)

[Общий адаптер](../src/avm2/display_spatial.cpp) · [Математика базиса](../src/avm2/matrix3d_components.cpp) · [Нативная регрессия](../tests/avm2_scene3d_translation.cpp) · [SWF-тест](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as)

Проверяются числовые преобразования; камера Stage, проецированные визуальные границы, маски и попадание ввода не входят в контракт.

С 0.2514 см. также [привязанную перспективную камеру](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md); это настройки и поиск ближайшей камеры, не перспективный вывод.

С 0.2515 см. [копирование локального Transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md): пространственная матрица и цвет копируются в цель без совместного владения, локальная камера цели сохраняется.

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.

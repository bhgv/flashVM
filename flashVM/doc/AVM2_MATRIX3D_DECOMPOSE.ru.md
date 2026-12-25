# Matrix3D.decompose

[English](AVM2_MATRIX3D_DECOMPOSE.md) · [Руководство](AVM2_SWF10_GEOMETRY.ru.md) · [Исполняемый урок](../examples/actionscript/swf10_geometry/README.ru.md)

## Синтаксис и доступность

```actionscript
import flash.geom.Matrix3D;

decompose(orientationStyle:String="eulerAngles"):Vector.<Vector3D>
```

Нативный AS3 API в проверяемом профиле SWF 10. Интерпретатор и JIT вызывают общую реализацию.

[Привязка](../src/avm2/matrix3d_component_values.cpp#L105) · [Числовая реализация](../src/avm2/matrix3d_components.cpp#L216)

## Параметры

orientationStyle — необязательная String с учётом регистра, по умолчанию Orientation3D.EULER_ANGLES (eulerAngles); варианты AXIS_ANGLE (axisAngle) и QUATERNION (quaternion). Углы компонент в радианах.

## Назначение, результат, побочные эффекты

Возвращает новый Vector.<Vector3D> с тремя независимыми элементами: перенос, поворот, масштаб. Euler хранит xyz в радианах; axis-angle — единичный xyz и угол w; quaternion — xyz и скаляр w. Перспектива и скос отбрасываются; нечётное отражение относится к scale.z. Источник неизменен.

## Ошибки и ограничения

Null-стиль даёт #2007, неизвестное имя #2187. Реализовано дополнение вырожденных осей; точное историческое поведение при вырождении ещё не принято. Неверное число аргументов обрабатывается #1063. Возможны ошибки выделения и бюджета VM, а при приведении значений — исключения скрипта.

## Владение и потоки

Экземпляры и возвращаемые управляемые значения принадлежат текущему контексту VM и освобождаются GC после потери достижимости. Не переносите живые ссылки в другой контекст. Вызов выполняется в потоке-владельце, не требует GPU и не ожидает устройство; приведение аргументов может исполнять скрипт.

## Проверяемые примеры

Вставьте этот фрагмент в конструктор класса документа из связанного урока (импортируйте использованные классы flash.geom).

```actionscript
var m:Matrix3D = new Matrix3D();
m.appendScale(2, 3, 4);
m.appendTranslation(10, 20, 30);
var parts:Vector.<Vector3D> = m.decompose();
trace(parts.length, parts[0].x, parts[2].z);
```

Ожидаемая трасса:

```text
3 10 4
```

[Компилируемый SWF 10 пример](../tests/fixtures/avm2/swf10/ComponentsMovie.as) · [Регрессия числовых и ABC-операций](../tests/avm2_matrix3d_components.cpp). В связанном уроке приведены команды ASC, проверка trace и запуск обеих форм исполнения. Случаи, отсутствующие в тестах, не считаются подтверждёнными.

[Все методы геометрии](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md)

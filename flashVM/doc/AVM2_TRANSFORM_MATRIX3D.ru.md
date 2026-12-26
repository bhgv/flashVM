# Transform.matrix3D

[English](AVM2_TRANSFORM_MATRIX3D.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)

## Синтаксис и доступность

```actionscript
import flash.geom.Transform;
import flash.geom.Matrix3D;

public function get matrix3D():Matrix3D
public function set matrix3D(value:Matrix3D):void
```

Профиль SWF 10, с версии FlashVM 0.2509. В SWF 9 свойство отсутствует,
динамическое чтение/запись дают ReferenceError #1069/#1056.

## Аргументы, результат и изменения

value — конечная пространственная матрица по столбцам binary32, перенос XYZ
в пикселях, либо null. С 0.2511 геттер возвращает тот же живой объект Matrix3D,
а не копию. Сеттер привязывает его к одному клипу и атомарно синхронизирует XY.
Методы изменения, position и rawData обновляют тот же клип. С 0.2512
[перенос x/y/z](AVM2_DISPLAYOBJECT_Z.ru.md) синхронизируется в обоих направлениях,
не заменяя живой объект. Запись z=0 также переводит affine в 3D. Чтение rawData
и position, clone() и getRelativeMatrix3D() возвращают независимые значения.
Пока поза задана, getter matrix возвращает null. Запись обычной matrix
снимает привязку; matrix3D=null сбрасывает локальную affine и удаляет позу.
Запись null в [matrix](AVM2_TRANSFORM_MATRIX.ru.md) переводит локальную affine
в пространственную форму, сохраняя уже заданную позу.

## Ошибки, владение и ограничения

Неверный тип — TypeError #1034; нечисловые коэффициенты — ArgumentError #2004.
Привязка той же матрицы к второму DisplayObject даёт ArgumentError #2189
(см. [эталон TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)).
Используйте clone() для второго клипа или предварительно отвяжите первый.
При неверном входе или отказе выделения прежние ссылки, affine и коэффициенты
сохраняются. Обе ссылки управляются GC, в том числе недостижимые циклы.
Только поток-владелец, без переноса объектов между контекстами.
Изменение привязанной матрицы запрашивает вывод без ожидания устройства.

PerspectiveProjection, копирование всего
Проецированный вывод, границы и ввод остаются открыты. Весь внешний эталон
[geom_transform](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt)
пока не принят.

С 0.2513 та же матрица также синхронизирует [масштабы и углы](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md). Клон копирует коэффициенты, но не метаданные скалярных свойств.

## Пример

```actionscript
var pose:Matrix3D = new Matrix3D();
pose.appendTranslation(50, 20, 100);
group.transform.matrix3D = pose;
pose.appendTranslation(30, 0, 0);
trace(group.transform.matrix3D === pose, group.transform.matrix3D.position);
```

```text
true Vector3D(80, 20, 100)
```

[C ABI](FVM_SCENE3D_CLIP_BIND_MATRIX3D.ru.md) · [Адаптер](../src/avm2/transform_spatial.cpp#L71)

С 0.2514 см. также [привязанную перспективную камеру](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md); это настройки и поиск ближайшей камеры, не перспективный вывод.

С 0.2515 [присваивание всего Transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) создаёт независимую Matrix3D назначения и сохраняет локальную камеру.

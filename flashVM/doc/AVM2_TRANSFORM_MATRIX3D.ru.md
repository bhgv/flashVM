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
в пикселях, либо null. Геттер возвращает независимую управляемую Matrix3D
или null, если явной позы нет. При записи копируются все 16 коэффициентов,
а шесть коэффициентов XY атомарно синхронизируются с прежним affine.
Пока поза задана, AS3 getter matrix возвращает null. Запись обычной matrix
снимает позу; matrix3D=null сохраняет текущую аффинную XY-аппроксимацию.
Правка полученной копии или исходной Matrix3D не меняет клип без новой записи.

## Ошибки, владение и ограничения

Неверный тип — TypeError #1034; нечисловые данные — ArgumentError #2004.
Ошибочный вход или отказ выделения сохраняют обе прежние матрицы. Возможны
ошибки VM при создании результата. Объекты VM принадлежат её контексту и
обрабатываются GC; нельзя переносить живые ссылки в чужой контекст. Сеттер
работает в потоке-владельце, не ждёт устройства, запрашивает обновление кадра.
Последующие скалярные изменения, perspectiveProjection, точное поведение
null в Player, копирование всего Transform, проекция, границы и ввод открыты.

## Пример

```actionscript
var pose:Matrix3D = new Matrix3D();
pose.appendTranslation(50, 20, 100);
group.transform.matrix3D = pose;
trace(group.transform.matrix3D.position);
```

```text
Vector3D(50, 20, 100)
```

[C ABI](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) · [Адаптер](../src/avm2/transform_spatial.cpp#L65)

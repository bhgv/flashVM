# Transform.matrix

[English](AVM2_TRANSFORM_MATRIX.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)

## Синтаксис и доступность

```actionscript
import flash.geom.Matrix;

public function get matrix():Matrix
public function set matrix(value:Matrix):void
```

Локальное двумерное преобразование DisplayObject. Доступно в SWF 9 и далее.
Профиль SWF 10 распознаёт пространственные позы; перевод в 3D при null
поддержан начиная с FlashVM 0.2510.

## Параметры и результат

Matrix содержит a,b,c,d (безразмерные линейные коэффициенты), tx,ty (перенос
в пикселях родителя). Геттер возвращает новую независимую управляемую Matrix
либо null в SWF 10 при заданной пространственной позе. Сеттер копирует шесть
коэффициентов; в SWF 10 ненулевое присваивание удаляет пространственную
позу. Входной объект не удерживается. Запись null в matrix в SWF 10
переводит текущую локальную affine в Matrix3D с binary32, не изменяя
уже заданную пространственную позу.

В SWF 9 прежние операции не предоставляют пространственную функциональность,
а при null возникает TypeError #2007. Для сброса пространственного
преобразования в SWF 10 присвоить null в [matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md):
локальная affine становится единичной, в отличие от независимого C ABI
с двумя null, который сохраняет affine.

## Ошибки, владение и исполнение

Неверные данные, ошибки приведения, выделения и скрипта передаются вызывающему.
Перевод в 3D в SWF 10 использует прежнее чтение локальной affine, которое может
вызвать callback приведения свойств, затем общий транзакционный C API.
Бесконечные коэффициенты не публикуются, неверные пространственные данные
дают ArgumentError #2004. При отказе числовой транзакции частичной записи
нет. Побочные эффекты callback при чтении это не отменяет.
Матрица принадлежит VM; ручное освобождение не нужно. Только
поток-владелец; сеттер запрашивает вывод, но не ждёт GPU или хоста.
Запись обычной Matrix отвязывает живую Matrix3D; дальнейшие изменения
прежней матрицы не меняют клип. Проекция, обратная синхронизация скаляров
и копирование Transform пока не приняты.

## Пример

```actionscript
var t:Transform = group.transform;
t.matrix = new Matrix(2, 3, 4, 5, 6, 7);
t.matrix = null;
trace(t.matrix == null, t.matrix3D.rawData);
t.matrix3D = null;
trace(t.matrix);
```

```text
true 2,3,0,0,4,5,0,0,0,0,1,0,6,7,0,1
(a=1, b=0, c=0, d=1, tx=0, ty=0)
```

[Чтение](../src/avm2/display_transform.cpp#L98) ·
[Запись](../src/avm2/display_transform.cpp#L138) ·
[Перевод в 3D](../src/avm2/transform_spatial.cpp#L109) ·
[Преобразование C ABI](FVM_SCENE3D_FROM_AFFINE.ru.md) ·
[Транзакция](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md)

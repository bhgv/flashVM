# MovieClip

[English](../en/MovieClip.md)

MovieClip — контейнер списка отображения со своей системой координат и таймлайном. В нём можно разместить символ, рисунок, растровое изображение, текст и другие клипы. Потомки одного родителя рисуются по глубине: больший номер оказывается сверху.

## Создание и глубина

[Пустой клип](MovieClip.createEmptyMovieClip.md) · [Символ из библиотеки](MovieClip.attachMovie.md) · [Копия клипа](MovieClip.duplicateMovieClip.md) · [Глубина](MovieClip.getDepth.md) · [Следующая верхняя глубина](MovieClip.getNextHighestDepth.md) · [Текстовое поле](MovieClip.createTextField.md)

## Таймлайн

Текущий кадр и состояние воспроизведения принадлежат конкретному клипу. Номер кадра начинается с 1. Внешнее содержимое публикуется после загрузки.

[Текущий кадр](MovieClip._currentframe.md) · [Переход и остановка](MovieClip.gotoAndStop.md) · [Переход и воспроизведение](MovieClip.gotoAndPlay.md) · [Загруженное содержимое](MovieClip.getBytesTotal.md)

## Геометрия и оформление

Рисунок создаётся в локальных пикселях. Координаты сцены учитывают положение, масштаб и поворот всех родителей. На схеме клип перенесён на (30, 20) и сохраняет единичный масштаб. Локальная точка (10, 8) соответствует точке (40, 28) на сцене.

![Локальные координаты MovieClip и координаты сцены](../images/movieclip-coordinates-ru.svg)

[Преобразование в координаты сцены](MovieClip.localToGlobal.md) · [Обратное преобразование](MovieClip.globalToLocal.md) · [Габариты](MovieClip.getBounds.md) · [Попадание](MovieClip.hitTest.md) · [Заливка](MovieClip.beginFill.md) · [Обводка](MovieClip.lineStyle.md) · [Маска](MovieClip.setMask.md) · [Миниатюра](MovieClip.snapshotBitmap.md)

## Пример

Создайте дочерний клип, перенесите его и нарисуйте прямоугольник. Преобразование записывает координаты сцены в исходный объект точки. В Output появится `40, 28`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
clip._y = 20;
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var point = [];
point.x = 10;
point.y = 8;
clip.localToGlobal(point);
trace(point.x + ", " + point.y);
```

## Доступность

MovieClip доступен в классическом Flash и в AVM1 FlashVM. Версии и особенности каждой операции указаны в её статье. Методы работают в автономном FlashVM и в связке FlashVM с DisVM.

[Редактирование символов](../../MOVIECLIP-AUTHORING.ru.md) · [Список методов Flash](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html) · [Регистрация методов](../../../flashVM/src/standard/movieclip_method_bindings.inc#L143)

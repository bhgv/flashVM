# MovieClip.createEmptyMovieClip

[English](../en/MovieClip.createEmptyMovieClip.md)

Создаёт пустой однокадровый клип внутри существующего. В нём можно рисовать, добавлять потомков и размещать загруженную графику.

## Синтаксис

```actionscript
parent.createEmptyMovieClip(name:String, depth:Number):MovieClip
```

## Параметры

- `name` — Имя экземпляра в родителе. Используйте уникальную строку без символа NUL.
- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.

## Результат и ошибки

Возвращает новый клип и помещает его на заданную глубину. Занятый слот заменяется. Потомок загруженного содержимого получает доступ к библиотеке символов. Ошибка имени или глубины возникает до публикации.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Нарисуйте три стороны фона подписи. Заливка замкнёт четвёртую сторону. В журнале появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getNextHighestDepth](MovieClip.getNextHighestDepth.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_attachment.inc#L20) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#createEmptyMovieClip%28%29)

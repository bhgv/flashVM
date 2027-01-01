# MovieClip.duplicateMovieClip

[English](../en/MovieClip.duplicateMovieClip.md)

Создаёт соседний экземпляр у того же родителя. Копия начинает с кадра 1, получает собственный таймлайн, копию поддерживаемых параметров отображения и контуров.

## Синтаксис

```actionscript
clip.duplicateMovieClip(name:String, depth:Number, [initObject:Object]):MovieClip
```

## Параметры

- `name` — Имя экземпляра в родителе. Используйте уникальную строку без символа NUL.
- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.
- `initObject` — Необязательный объект. Его перечислимые свойства копируются в новый клип до вызова зарегистрированного конструктора. Примитивные значения игнорируются.

## Результат и ошибки

Возвращает новый клип либо undefined для отсоединённого или верхнего клипа. Переменные сценария и динамически размещённых детей инициализируйте отдельно. Далее рисование и очистка независимы. Копии могут ссылаться на общие живые текстуры заливки.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Скопируйте нарисованный прямоугольник, сдвиньте копию вправо и очистите оригинал. В журнале появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var copy = clip.duplicateMovieClip("copy", 11);
copy._x = 50;
clip.clear();
trace(copy._width);
```

[MovieClip](MovieClip.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [MovieClip.clear](MovieClip.clear.md) · [MovieClip.removeMovieClip](MovieClip.removeMovieClip.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DUPLICATE.md) · [Реализация](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L163) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#duplicateMovieClip%28%29)

# Video.smoothing

[English](../en/Video.smoothing.md)

Выбирает интерполяцию при масштабировании видео. False во FlashVM включает выбор ближайшего пикселя.

## Синтаксис

```actionscript
smoothing:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Доступно во FlashVM после инициализации прототипа при размещении Video.

## Пример

Разместите Video с именем screen на шкале времени.

```actionscript
screen.smoothing = true;
trace(screen.smoothing);
```

## См. также

[Video._width](Video._width.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#smoothing)

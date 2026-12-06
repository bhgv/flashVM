# MovieClip.setMask

[English](../en/MovieClip.setMask.md)

Обрезать видимую и интерактивную области MovieClip по маске.

## Синтаксис

```actionscript
clip.setMask(mask:Object):Void
```

## Контракт

Передайте живой клип-маску или путь к нему. Векторное покрытие задаётся заливками. В режиме кэша SWF 8 покрытие может задаваться отрисованной альфой. Передайте null, чтобы снять маску. Источник и цель должны быть в одном контексте FlashVM.

## Доступность

Flash Player 6–8 · векторный и растровый режимы FlashVM

## Пример

```actionscript
artwork.setMask(windowShape);
// Invoke to restore the complete artwork.
artwork.setMask(null);
```

[Руководство](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md)

# Stage.scaleMode

[English](../en/Stage.scaleMode.md)

Выбирает масштабирование в области хоста. showAll показывает весь кадр, noBorder заполняет область с обрезкой, exactFit растягивает, noScale сохраняет исходный масштаб.

## Синтаксис

```actionscript
scaleMode:String
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
trace(Stage.height);
```

## См. также

[Stage](Stage.md) · [Stage.align](Stage.align.md) · [Stage.width](Stage.width.md) · [Stage.height](Stage.height.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#scaleMode)

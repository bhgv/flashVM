# Stage.scaleMode

[English](../en/Stage.scaleMode.md)

Выбирает масштабирование в области хоста. showAll показывает весь кадр, noBorder заполняет область с обрезкой, exactFit растягивает, noScale сохраняет исходный масштаб.

## Синтаксис

```actionscript
scaleMode:String
```

Режим по умолчанию — `showAll`. Неизвестное значение оставляет текущий режим. Изменение сразу учитывается при размещении. Только в режиме `noScale` свойства размеров читают размер области хоста, а последующее изменение этой области вызывает [onResize](Stage.onResize.md).

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
trace(Stage.height);
```

## См. также

[Stage](Stage.md) · [Stage.align](Stage.align.md) · [Stage.width](Stage.width.md) · [Stage.height](Stage.height.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#scaleMode)

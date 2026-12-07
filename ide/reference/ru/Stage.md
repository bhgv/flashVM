# Stage

[English](../en/Stage.md)

Настраивает показ ролика в области хоста и позволяет наблюдать за изменением её размера.

## Синтаксис

```actionscript
Stage
```

Один объект Stage описывает область всего ролика. Клипы в одном контексте используют общий Stage. У вложенных клипов и панелей IDE своя геометрия. Для чтения текущего размера окна задайте режим [noScale](Stage.scaleMode.md) и подпишитесь на [onResize](Stage.onResize.md).

![Режимы showAll, noBorder, exactFit и noScale](../images/stage-scale.svg)

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.width);
```

## См. также

[Stage.scaleMode](Stage.scaleMode.md) · [Stage.align](Stage.align.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html)

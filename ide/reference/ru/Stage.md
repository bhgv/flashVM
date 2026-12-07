# Stage

[English](../en/Stage.md)

Настраивает показ ролика в области хоста и позволяет наблюдать за изменением её размера.

## Синтаксис

```actionscript
Stage
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.width);
```

## См. также

[Stage.scaleMode](Stage.scaleMode.md) · [Stage.align](Stage.align.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html)

# Stage.width

[English](../en/Stage.width.md)

Читает логическую ширину сцены в пикселях. В режиме noScale размер следует за областью хоста.

## Синтаксис

```actionscript
width:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#width)

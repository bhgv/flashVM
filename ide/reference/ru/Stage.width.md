# Stage.width

[English](../en/Stage.width.md)

Читает логическую ширину сцены в пикселях. В режиме noScale размер следует за областью хоста.

## Синтаксис

```actionscript
width:Number
```

Только для чтения. В режимах `showAll`, `noBorder` и `exactFit` свойство возвращает ширину из заголовка SWF. В `noScale` возвращает ширину области хоста в логических пикселях. Пока хост не передал размер, используется ширина из SWF. Вторую ось возвращает [Stage.height](Stage.height.md).

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#width)

# Stage.height

[English](../en/Stage.height.md)

Читает логическую высоту сцены в пикселях. В режиме noScale размер следует за областью хоста.

## Синтаксис

```actionscript
height:Number
```

Только для чтения. В режимах `showAll`, `noBorder` и `exactFit` свойство возвращает высоту из заголовка SWF. В `noScale` возвращает высоту области хоста в логических пикселях. Пока хост не передал размер, используется высота из SWF. Вторую ось возвращает [Stage.width](Stage.width.md).

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.height);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#height)

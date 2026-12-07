# Stage.showMenu

[English](../en/Stage.showMenu.md)

Сохраняет предпочтение видимости меню сцены. Стандартные пункты определяет классический плеер.

## Синтаксис

```actionscript
showMenu:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
Stage.showMenu = false;
trace(Stage.showMenu);
```

## См. также

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#showMenu)

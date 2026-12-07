# Key

[English](../en/Key.md)

Читает виртуальное состояние клавиатуры и позволяет подписаться на переходы клавиш. Удержание удобно опрашивать, а отдельные действия выполнять из обработчика.

## Синтаксис

```actionscript
Key
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { if (Key.isDown(Key.LEFT)) { trace("Left"); } };
Key.addListener(keyboard);
```

## См. также

[Key.isDown](Key.isDown.md) · [Key.getCode](Key.getCode.md) · [Key.addListener](Key.addListener.md) · [Key.removeListener](Key.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html)

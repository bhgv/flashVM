# Key.BACKSPACE

[English](../en/Key.BACKSPACE.md)

Виртуальный код 8 для клавиши Backspace. Передавайте именованный код в isDown.

## Синтаксис

```actionscript
BACKSPACE:Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
trace(Key.BACKSPACE); // 8
```

## См. также

[Key](Key.md) · [Key.isDown](Key.isDown.md) · [Key.getCode](Key.getCode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#BACKSPACE)

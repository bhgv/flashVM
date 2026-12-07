# Key.ENTER

[English](../en/Key.ENTER.md)

Виртуальный код 13 для клавиши Enter. Передавайте именованный код в isDown.

## Синтаксис

```actionscript
ENTER:Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
trace(Key.ENTER); // 13
```

## См. также

[Key](Key.md) · [Key.isDown](Key.isDown.md) · [Key.getCode](Key.getCode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#ENTER)

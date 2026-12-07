# Key.CAPSLOCK

[English](../en/Key.CAPSLOCK.md)

Виртуальный код 20 для клавиши Caps Lock. Передавайте именованный код в isToggled.

## Синтаксис

```actionscript
CAPSLOCK:Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
trace(Key.CAPSLOCK); // 20
```

## См. также

[Key](Key.md) · [Key.isToggled](Key.isToggled.md) · [Key.getCode](Key.getCode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#CAPSLOCK)

# Key.isDown

[English](../en/Key.isDown.md)

Проверяет, удерживается ли виртуальная клавиша. Одновременно могут удерживаться несколько клавиш.

## Синтаксис

```actionscript
isDown(code:Number):Boolean
```

## Параметры

- `code` — Виртуальный код 1–255. Используйте константу Key, если она есть. Пропущенное значение или код вне диапазона дают false.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
trace(Key.isDown(Key.SHIFT));
```

## См. также

[Key](Key.md) · [Key.isToggled](Key.isToggled.md) · [Key.SHIFT](Key.SHIFT.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#isDown%28%29)

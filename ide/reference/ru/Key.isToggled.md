# Key.isToggled

[English](../en/Key.isToggled.md)

Проверяет состояние переключателя независимо от физического удержания клавиши. FlashVM предоставляет Caps Lock и Num Lock.

## Синтаксис

```actionscript
isToggled(code:Number):Boolean
```

## Параметры

- `code` — Key.CAPSLOCK или 144 для Num Lock в FlashVM. Остальные коды дают false.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
trace(Key.isToggled(Key.CAPSLOCK));
```

## См. также

[Key](Key.md) · [Key.CAPSLOCK](Key.CAPSLOCK.md) · [Key.isDown](Key.isDown.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#isToggled%28%29)

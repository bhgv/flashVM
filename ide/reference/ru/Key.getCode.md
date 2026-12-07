# Key.getCode

[English](../en/Key.getCode.md)

Читает виртуальный код последней известной нажатой клавиши. Чтобы проверить, удерживается ли она сейчас, вызовите isDown.

## Синтаксис

```actionscript
getCode():Number
```

## Результат и поведение

Возвращает ноль до публикации кода хостом. Отпускание клавиши может оставить последний код прежним.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(keyboard);
```

## См. также

[Key](Key.md) · [Key.getAscii](Key.getAscii.md) · [Key.isDown](Key.isDown.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#getCode%28%29)

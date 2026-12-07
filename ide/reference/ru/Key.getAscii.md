# Key.getAscii

[English](../en/Key.getAscii.md)

Читает ASCII-код последнего перехода клавиатуры, переданного хостом. Введённый текст Unicode читайте через TextField.text.

## Синтаксис

```actionscript
getAscii():Number
```

## Результат и поведение

Возвращает ASCII-код или ноль, если символа нет. Код клавиши и текст хранятся отдельно.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.589. В FlashVM объект Key доступен, когда хост устанавливает пространство клавиатуры и передаёт ввод. Плеер SDL и DesktopIDE подают ввод в свой контекст.

## Пример

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { trace(Key.getAscii()); };
Key.addListener(keyboard);
```

## См. также

[Key](Key.md) · [Key.getCode](Key.getCode.md) · [TextField.text](TextField.text.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#getAscii%28%29)

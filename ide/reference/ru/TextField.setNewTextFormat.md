# TextField.setNewTextFormat

[English](../en/TextField.setNewTextFormat.md)

Задать формат текста, который будет введён позже или назначен пустому полю.

## Синтаксис

```actionscript
field.setNewTextFormat(format:TextFormat):Void
```

## Контракт

Передайте [TextFormat](TextFormat.md) с настройками будущего текста. Поле хранит собственную копию. Для немедленного изменения существующего текста используется [setTextFormat](TextField.setTextFormat.md). Вызов не возвращает значения.

## Доступность

Flash Player 6–8 · текстовая библиотека FlashVM

## Пример

```actionscript
var format = new TextFormat();
format.color = 0x246D87;
field.setNewTextFormat(format);
field.text = "New text";
```

[Руководство](../../../flashVM/doc/STANDARD_TEXT.ru.md)

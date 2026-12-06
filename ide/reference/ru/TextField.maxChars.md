# TextField.maxChars

[English](../en/TextField.maxChars.md)

Задаёт предельную длину пользовательского ввода. У нового поля 0, то есть отдельного ограничения ввода нет.

## Синтаксис

```actionscript
field.maxChars:Number
```

## Результат и ошибки

Положительный предел проверяется в единицах UTF-16 без учёта заменяемого выделения. Ввод вставляет целые скаляры Unicode. На запись из скрипта действуют пределы хранения поля.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `6`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.maxChars = 6;
trace(field.maxChars);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.type](TextField.type.md) · [TextField.restrict](TextField.restrict.md) · [Руководство по реализации](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_edit.cpp#L192) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxChars)

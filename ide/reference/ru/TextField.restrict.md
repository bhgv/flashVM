# TextField.restrict

[English](../en/TextField.restrict.md)

Фильтрует символы подтверждённого клавиатурного ввода. По умолчанию ограничений нет.

## Синтаксис

```actionscript
field.restrict:String
```

## Результат и ошибки

Шаблон задаёт разрешённые символы или диапазоны, например `0-9`. Знак `^` переключает включение и исключение, обратная косая черта экранирует знаки шаблона. Пустая строка запрещает ввод. Присвойте null для снятия ограничения. Правки из скрипта доступны.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `0-9`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.restrict = "0-9";
trace(field.restrict);
```

[TextField](TextField.md) · [TextField.maxChars](TextField.maxChars.md) · [TextField.type](TextField.type.md) · [TextField.text](TextField.text.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_input_policy.cpp#L29) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#restrict)

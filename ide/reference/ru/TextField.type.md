# TextField.type

[English](../en/TextField.type.md)

Выбирает показ текста или клавиатурное редактирование. Новое поле имеет тип `dynamic`.

## Синтаксис

```actionscript
field.type:String
```

## Результат и ошибки

Укажите `input`, чтобы видимое размещённое поле принимало фокус и ввод. Значение `dynamic` задаёт поле вывода. Запись в `text` доступна в обоих режимах.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `input`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
trace(field.type);
```

[TextField](TextField.md) · [TextField.selectable](TextField.selectable.md) · [TextField.maxChars](TextField.maxChars.md) · [TextField.restrict](TextField.restrict.md) · [TextField.onChanged](TextField.onChanged.md) · [Руководство по реализации](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2968) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#type)

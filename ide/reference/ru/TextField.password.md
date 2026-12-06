# TextField.password

[English](../en/TextField.password.md)

Маскирует отображаемый текст поля. Начальное значение — false.

## Синтаксис

```actionscript
field.password:Boolean
```

## Результат и ошибки

При true каждый скаляр Unicode отображается звёздочкой, переводы строк сохраняются. Свойство `text` и индексы выделения относятся к исходному содержимому. Обращайтесь с ним как с конфиденциальным текстом.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.password = true;
trace(field.password);
```

[TextField](TextField.md) · [TextField.text](TextField.text.md) · [TextField.type](TextField.type.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2148) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#password)

# TextField.removeTextField

[English](../en/TextField.removeTextField.md)

Отсоединяет созданный скриптом TextField и освобождает его глубину у родителя.

## Синтаксис

```actionscript
field.removeTextField():Void
```

## Результат и ошибки

Без возвращаемого значения. FlashVM удаляет динамически созданные поля с неотрицательной глубины. Поля таймлайна, отрицательной глубины и уже отсоединённые остаются прежними. Сохранённая ссылка удерживает отсоединённое поле, у которого `getDepth` даёт undefined.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Удалите поле и проверьте, что у сохранённой ссылки нет глубины размещения. В Output появится `undefined`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.removeTextField();
trace(field.getDepth());
```

[TextField](TextField.md) · [TextField.getDepth](TextField.getDepth.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1683) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#removeTextField%28%29)

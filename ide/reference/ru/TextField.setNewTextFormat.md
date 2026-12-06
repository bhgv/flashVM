# TextField.setNewTextFormat

[English](../en/TextField.setNewTextFormat.md)

Устанавливает шаблон форматирования при последующей записи текста и вставке в пустое поле.

## Синтаксис

```actionscript
field.setNewTextFormat(format:TextFormat):Void
```

## Параметры

- `format` — Объект `TextFormat` из того же контекста. Параметры null и undefined сохраняют прежние значения соответствующих атрибутов.

## Результат и ошибки

Без возвращаемого значения. Поле хранит свою копию. Существующий текст сохраняет текущий вид до изменения содержимого или явного форматирования. Отсутствующий шрифт и неподдержанные параметры могут вызвать ошибку до сохранения шаблона.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Измените шаблон до записи подписи и затем прочитайте применённый формат. В Output появится `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var format = field.getNewTextFormat();
format.size = 18;
field.setNewTextFormat(format);
field.text = "Ready";
var applied = field.getTextFormat();
trace(applied.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.getNewTextFormat](TextField.getNewTextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1780) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#setNewTextFormat%28%29)

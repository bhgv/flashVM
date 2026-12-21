# flash.text.TextField

[English](../en/flash.text.TextField.md)

Объект отображения текста Unicode. Чтобы пользователь мог его редактировать, установите для `type` значение `"input"`. Присваивание `text` заменяет содержимое. Задайте `defaultTextFormat` до присваивания текста или вызовите [setTextFormat](flash.text.TextField.setTextFormat.md) для уже существующего диапазона.

![Поле, абзац и оформление символов](../../images/text-format.svg)

## Пример

```actionscript
import flash.text.TextField;

var label:TextField = new TextField();
label.width = 240;
label.text = "Готово";
addChild(label);
```

Атрибуты символов и абзацев описаны в [TextFormat](flash.text.TextFormat.md), содержимое поля — в [TextField.text](flash.text.TextField.text.md).

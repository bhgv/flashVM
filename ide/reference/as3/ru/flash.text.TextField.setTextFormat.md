# flash.text.TextField.setTextFormat

[English](../en/flash.text.TextField.setTextFormat.md)

Применяет [TextFormat](flash.text.TextFormat.md) к тексту, который уже находится в [TextField](flash.text.TextField.md).

## Синтаксис

```actionscript
setTextFormat(format:TextFormat, beginIndex:int = -1, endIndex:int = -1):void
```

## Параметры

- `format` задаёт изменяемые атрибуты. Атрибуты, оставленные пустыми, сохраняют прежние значения.
- `beginIndex` — первая позиция UTF-16, начиная с нуля.
- `endIndex` — первая позиция UTF-16 за пределами диапазона. Оставьте оба индекса равными `-1`, чтобы оформить всё поле. Передайте только начало, чтобы оформить один символ.

## Результат и ошибки

Метод возвращает `void`. Вызывайте метод после вставки текста. Позиции за пределами поля могут вызвать ошибку диапазона. Для части текста FlashVM поддерживает цвет и подчёркивание. Стиль будущего текста задаёт `defaultTextFormat`.

## Пример

```actionscript
var style:TextFormat = new TextFormat();
style.color = 0x155979;
field.setTextFormat(style, 0, 3);
```

Фильм подчёркивает и окрашивает первый символ строки `Draft`. В выводе проверяются длина поля и цвет, возвращённый методом [getTextFormat](flash.text.TextField.getTextFormat.md).

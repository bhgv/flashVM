# TextField

[English](../en/TextField.md)

TextField отображает подпись, абзац или редактируемый текст внутри MovieClip. Создайте поле через [createTextField](MovieClip.createTextField.md) или разместите его в таймлайне. Для редактирования задайте [тип input](TextField.type.md) и установите фокус.

## Текст и оформление

[Обычный текст](TextField.text.md) · [HTML](TextField.htmlText.md) · [Текущий формат](TextField.setTextFormat.md) · [Формат нового текста](TextField.setNewTextFormat.md) · [TextFormat](TextFormat.md) · [Встроенные шрифты](TextField.embedFonts.md)

## Прокрутка и размеры

[Перенос строк](TextField.wordWrap.md) пересчитывает визуальные строки по ширине поля. При фиксированной высоте `scroll` указывает номер первой видимой строки с единицы. `bottomScroll` показывает последнюю полностью помещающуюся строку. На схеме область просмотра начинается со строки 2 и вмещает две строки.

![Строки TextField в области просмотра](../images/textfield-viewport-ru.svg)

[Прокрутка по вертикали](TextField.scroll.md) · [Прокрутка по горизонтали](TextField.hscroll.md) · [Подгонка рамки](TextField.autoSize.md) · [Размер текста](TextField.textHeight.md) · [Наблюдение за прокруткой](TextField.onScroller.md)

## Ввод и индексы

[Длина](TextField.length.md), [замена диапазона](TextField.replaceText.md) и форматы используют единицы UTF-16. [Расширения FlashVM для каретки](TextField.getCaretX.md) и [предпросмотра выделения](TextField.setSelectionPreview.md) используют [скаляры Unicode](TextField.getScalarCount.md). Например, символ вне базовой многоязычной плоскости занимает две единицы UTF-16 и даёт один скаляр.

[Привязка переменной](TextField.variable.md) · [Событие редактирования](TextField.onChanged.md) · [Ограничение ввода](TextField.restrict.md) · [Замена выделенного](TextField.replaceSel.md)

## Пример

Запустите со шрифтом по умолчанию. Создайте поле на глубине 12 и запишите три строки. Высоты достаточно для одной строки. После перехода на последнюю строку в Output появится `3`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = field.maxscroll;
trace(field.scroll);
```

## Доступность

Классический Flash Player 6 и новее. FlashVM поддерживает интерфейс AVM1 до SWF 8 в автономном и парном проигрывателе с текстовой библиотекой. Раскладке нужен доступный зарегистрированный или встроенный шрифт.

[Модель текста FlashVM](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Текст из таймлайна](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Справочник Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html)

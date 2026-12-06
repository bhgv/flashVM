# TextField.getNewTextFormat

[English](../en/TextField.getNewTextFormat.md)

Читает шаблон формата для нового или вставляемого текста.

## Синтаксис

```actionscript
field.getNewTextFormat():TextFormat
```

## Результат и ошибки

Возвращает независимый снимок TextFormat. Измените его и передайте в `setNewTextFormat`, чтобы применить правки. Лишние аргументы не поддерживаются.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Прочитайте шаблон, измените размер, сохраните его и прочитайте новую копию. В Output появится `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var future = field.getNewTextFormat();
future.size = 18;
field.setNewTextFormat(future);
var saved = field.getNewTextFormat();
trace(saved.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1741) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getNewTextFormat%28%29)

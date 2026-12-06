# TextField.setSelectionPreview

[English](../en/TextField.setSelectionPreview.md)

Рисует выделение и каретку для своего редактора с учётом раскладки поля. Предпросмотр независим от настоящего выделения и фокуса.

## Синтаксис

```actionscript
field.setSelectionPreview(anchor:Number, caret:Number, fill:Number, ink:Number):Void
```

## Параметры

- `anchor` — Положение начала выделения с нуля в скалярах Unicode. Значение −1 скрывает предпросмотр.
- `caret` — Индекс подвижной границы в скалярах Unicode или −1 для скрытия. При равных границах видна каретка.
- `fill` — Целый цвет RGB `0xRRGGBB` фона выделения.
- `ink` — Целый цвет RGB `0xRRGGBB` каретки.

## Результат и ошибки

Без возвращаемого значения. Индексы должны быть конечными целыми числами. Для видимого предпросмотра используйте текущий диапазон скаляров. Рисование следует раскладке и отсечению поля. Текст остаётся прежним.

## Доступность

Расширение AVM1 FlashVM · Текстовая библиотека в автономном и парном FlashVM.

## Пример

В окне подсветите три средних буквы в режиме предпросмотра, сохранив текст. В Output появится `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.setSelectionPreview(1, 4, 10930941, 3434393);
trace(field.text);
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.replaceSel](TextField.replaceSel.md) · [Руководство по реализации](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_preview_methods.inc#L25)

# TextField.onChanged

[English](../en/TextField.onChanged.md)

Обрабатывает пользовательские изменения, внесённые подтверждённым вводом текста или клавишами редактирования.

## Синтаксис

```actionscript
field.onChanged = function():Void { /* ... */ };
listener.onChanged = function(changedField:TextField):Void { /* ... */ };
```

## Параметры

- `changedField` — Зарегистрированный слушатель получает изменённый TextField. В FlashVM прямой обработчик вызывается у самого поля без явного аргумента.

## Результат и ошибки

FlashVM публикует правку, затем вызывает обработчик поля и зарегистрированных слушателей. Чтение `text` в обработчике даёт новое содержимое. Присваивания и замены из скрипта выполняются по правилам программных правок.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запустите в окне со шрифтом, поставьте фокус на поле и введите один символ. Обработчик поля выведет новый текст в Output.

```actionscript
function changed() {
    trace(this.text);
}
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.border = true;
field.onChanged = changed;
Selection.setFocus(field);
```

[TextField](TextField.md) · [TextField.type](TextField.type.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onScroller](TextField.onScroller.md) · [TextField.text](TextField.text.md) · [Руководство по реализации](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_edit.cpp#L130) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#event:onChanged)

# TextField.onScroller

[English](../en/TextField.onScroller.md)

Обрабатывает изменения фактической позиции или диапазона прокрутки. Сюда входят пользовательская и программная прокрутка, а также правки раскладки, меняющие параметры прокрутки.

## Синтаксис

```actionscript
field.onScroller = function(scrolledField:TextField):Void { /* ... */ };
```

## Параметры

- `scrolledField` — Исходный TextField у обработчика самого поля и слушателей.

## Результат и ошибки

FlashVM сначала публикует новое состояние. Затем вызывает обработчик поля и слушателей в порядке регистрации. При сохранении прежних значений событие не возникает.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Установите обработчик после раскладки в небольшой области и измените верхнюю видимую строку. В Output появится `2`.

```actionscript
function scrolled(source) {
    trace(source.scroll);
}
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.onScroller = scrolled;
field.scroll = 2;
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onChanged](TextField.onChanged.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL_EVENTS.ru.md) · [Реализация](../../../flashVM/src/standard/text_listeners.cpp#L469) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#event:onScroller)

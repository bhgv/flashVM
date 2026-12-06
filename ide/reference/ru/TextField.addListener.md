# TextField.addListener

[English](../en/TextField.addListener.md)

Регистрирует объект для получения событий поля. Реализуйте на нём `onScroller` или `onChanged`, если они нужны.

## Синтаксис

```actionscript
field.addListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект-слушатель из того же контекста FlashVM.

## Результат и ошибки

Возвращает true при успехе и при повторной регистрации того же объекта. Аргумент, который не является объектом, даёт false. Порядок регистрации сохраняется. Поле может удерживать до 4096 слушателей.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запустите код в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var observer = [];
trace(field.addListener(observer));
```

[TextField](TextField.md) · [TextField.removeListener](TextField.removeListener.md) · [TextField.onChanged](TextField.onChanged.md) · [TextField.onScroller](TextField.onScroller.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL_EVENTS.ru.md) · [Реализация](../../../flashVM/src/standard/text_listeners.cpp#L233) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#addListener%28%29)

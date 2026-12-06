# TextField.removeListener

[English](../en/TextField.removeListener.md)

Снимает регистрацию слушателя поля по исходной ссылке на объект.

## Синтаксис

```actionscript
field.removeListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект-слушатель из того же контекста FlashVM.

## Результат и ошибки

Возвращает true, если регистрация снята, или false, если слушателя не было. Изменение действует на последующую доставку. Получатель из уже сформированного списка текущего события ещё может быть вызван.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запустите код в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var observer = [];
field.addListener(observer);
trace(field.removeListener(observer));
```

[TextField](TextField.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onChanged](TextField.onChanged.md) · [TextField.onScroller](TextField.onScroller.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL_EVENTS.ru.md) · [Реализация](../../../flashVM/src/standard/text_listeners.cpp#L355) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#removeListener%28%29)

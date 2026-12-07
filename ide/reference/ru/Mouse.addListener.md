# Mouse.addListener

[English](../en/Mouse.addListener.md)

Подписывает объект на onMouseDown, onMouseMove и onMouseUp. Подписка сохраняется до удаления или завершения контекста.

## Синтаксис

```actionscript
addListener(listener:Object):Void
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.595. FlashVM получает события основного указателя от хоста, в том числе от первого касания.

## Пример

```actionscript
var entry = new Object();
entry.onMouseDown = function() { trace(_root._xmouse); };
Mouse.addListener(entry);
```

## См. также

[Mouse](Mouse.md) · [Mouse.removeListener](Mouse.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MOUSE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#addListener%28%29)

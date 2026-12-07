# Mouse.removeListener

[English](../en/Mouse.removeListener.md)

Снимает подписку ранее зарегистрированного объекта. Передайте тот же объект.

## Синтаксис

```actionscript
removeListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Результат и поведение

Возвращает признак удаления. При последующей доставке этот получатель пропускается.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.595. FlashVM получает события основного указателя от хоста, в том числе от первого касания.

## Пример

```actionscript
var entry = new Object();
entry.onMouseDown = function() { trace(_root._xmouse); };
Mouse.addListener(entry);
trace(Mouse.removeListener(entry));
```

## См. также

[Mouse](Mouse.md) · [Mouse.addListener](Mouse.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MOUSE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#removeListener%28%29)

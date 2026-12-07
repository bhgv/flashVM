# Stage.removeListener

[English](../en/Stage.removeListener.md)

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
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
var entry = new Object();
entry.onResize = function() { trace(Stage.width); };
Stage.addListener(entry);
trace(Stage.removeListener(entry));
```

## См. также

[Stage](Stage.md) · [Stage.addListener](Stage.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#removeListener%28%29)

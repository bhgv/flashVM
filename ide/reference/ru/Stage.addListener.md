# Stage.addListener

[English](../en/Stage.addListener.md)

Подписывает объект на onResize. Подписка сохраняется до удаления или завершения контекста.

## Синтаксис

```actionscript
addListener(listener:Object):Void
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Пространство Stage пока не реализовано во FlashVM. Запускайте пример в классическом плеере. Во FlashVM область сцены задаёт приложение-хост.

## Пример

```actionscript
var entry = new Object();
entry.onResize = function() { trace(Stage.width); };
Stage.addListener(entry);
```

## См. также

[Stage](Stage.md) · [Stage.removeListener](Stage.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_QUALITY.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#addListener%28%29)

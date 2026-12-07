# Stage.addListener

[English](../en/Stage.addListener.md)

Подписывает объект на onResize. Подписка сохраняется до удаления или завершения контекста.

## Синтаксис

```actionscript
addListener(listener:Object):Void
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

Повторная регистрация того же объекта оставляет одну подписку. Подписка действует до явной отмены или закрытия контекста. Метод [onResize](Stage.onResize.md) вызывается без аргументов.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM с версии 0.2011. Доступно в самостоятельной FlashVM и в связке с DisVM.

## Пример

```actionscript
var entry = new Object();
entry.onResize = function() { trace(Stage.width); };
Stage.addListener(entry);
```

## См. также

[Stage](Stage.md) · [Stage.removeListener](Stage.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STAGE_VIEWPORT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#addListener%28%29)

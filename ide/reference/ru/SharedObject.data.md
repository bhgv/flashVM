# SharedObject.data

[English](../en/SharedObject.data.md)

Даёт доступ к изменяемой записи. Записывайте её свойства, затем вызывайте flush для сохранения.

## Синтаксис

```actionscript
data:Object
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Доступно при работе с локальными записями FlashVM. Для сохранения между запусками нужно хранилище хоста.

## Пример

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.speed = 8; trace(prefs.data.speed); }
```

## См. также

[SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.clear](SharedObject.clear.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#data)

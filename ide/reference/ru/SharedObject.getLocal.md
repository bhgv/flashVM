# SharedObject.getLocal

[English](../en/SharedObject.getLocal.md)

Открывает или создаёт локальную запись по имени и области. Вызовы с той же областью возвращают тот же объект в текущем контексте.

## Синтаксис

```actionscript
getLocal(name:String, [localPath:String], [secure:Boolean]):SharedObject
```

## Параметры

- `name` — Имя записи в области источника.
- `localPath` — Необязательный путь области. Допустим путь ролика или его предка. При пропуске действует область ролика.
- `secure` — True требует источник HTTPS и выбирает отдельную защищённую область.

## Результат и поведение

Возвращает SharedObject или null, если область либо хранилище не открывается. Новая запись создаётся с пустыми данными.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает локальные записи в SWF 6–8. Для сохранения между запусками нужно хранилище хоста, в плеере оно привязано к профилю.

## Пример

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { trace(prefs.data.volume); }
```

## См. также

[SharedObject](SharedObject.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.clear](SharedObject.clear.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#getLocal%28%29)

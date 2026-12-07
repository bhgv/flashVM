# SharedObject.flush

[English](../en/SharedObject.flush.md)

Кодирует текущую запись и просит хост немедленно её сохранить. Хранилище плеера возвращает Boolean.

## Синтаксис

```actionscript
flush([minDiskSpace:Number]):Object
```

## Параметры

- `minDiskSpace` — Необязательный запрашиваемый минимум свободного места в байтах.

## Результат и поведение

Локальный SOL поддерживает данные AMF0 при лимите записи 1 МиБ. Функции и нативные дескрипторы пропускаются. Для записи на диск нужно хранилище хоста.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает локальные записи в SWF 6–8. Для сохранения между запусками нужно хранилище хоста, в плеере оно привязано к профилю.

## Пример

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.theme = "light"; trace(prefs.flush(1024)); }
```

## См. также

[SharedObject](SharedObject.md) · [SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.getSize](SharedObject.getSize.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#flush%28%29)

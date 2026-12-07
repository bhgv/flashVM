# vfs.publishMessages

[English](../en/vfs.publishMessages.md)

Публикует корень обмена сообщениями для подключённого партнёра. Совпадающая входящая запись вызывает настроенный обработчик на потоке владельца FlashVM.

## Синтаксис

```actionscript
vfs.publishMessages(name:String, receiver:Object, firstType:Array, [...otherTypes]):Object
```

## Параметры

- `name` — Один новый компонент от корня соединения.
- `receiver` — Удерживаемый AS-объект, методы которого принимают массив байтов и дескриптор публикации.
- `firstType` — Плотный массив [имя, версия, тег отправки, метод приёма]. Имя — печатные ASCII 1–63 байта, версия — ненулевой UInt32, тег — точный UInt32.
- `otherTypes` — До 31 дополнительного описания. Теги отправки в порте должны различаться. Для режима только отправки опустите метод приёма, для режима только приёма укажите тег ноль.

## Результат и поведение

Возвращает дескриптор публикации. Ответ отправляйте внутри обработчика, закрывайте дескриптор вне обработчиков. Публикация действует до закрытия или завершения ролика либо сессии.

## Доступность

- Расширение FlashVM на потоке владельца ролика в плеере с локальным издателем Styx. Получатель использует парное соединение с DisVM.

## Пример

```actionscript
var receiver = new Object();
receiver.onSample = function(bytes, published) { published.send("app.sample", 1, bytes); };
var service = vfs.publishMessages("samples", receiver, ["app.sample", 1, 47, "onSample"]);
```

## См. также

[vfs](vfs.md) · [vfs.openMessages](vfs.openMessages.md) · [vfs.srecord](vfs.srecord.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_PUBLISH_MESSAGES.ru.md)

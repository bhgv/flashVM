# vfs.openMessages

[English](../en/vfs.openMessages.md)

Открывает опубликованный порт сообщений UniBus и регистрирует его именованные типы для соединения.

## Синтаксис

```actionscript
vfs.openMessages(root:String, firstType:Array, [...otherTypes]):Object
```

## Параметры

- `root` — Компонент имени опубликованного порта или null для порта UniBus по умолчанию.
- `firstType` — Плотный массив [имя, версия, тег отправки, метод приёма]. Имя — печатные ASCII 1–63 байта, версия — ненулевой UInt32, тег — точный UInt32.
- `otherTypes` — До 31 дополнительного описания. Теги отправки в порте должны различаться. Для режима только отправки опустите метод приёма, для режима только приёма укажите тег ноль.

## Результат и поведение

Возвращает порт с send, pump и close. Отправка копирует до 16 384 байтов. Pump отправляет очередь и доставляет ответы владельцу. Открытие и обмен могут ждать партнёра. По завершении закройте порт.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

До открытия опубликуйте на партнёре порт samples с согласованным описанием app.sample версии 1.

```actionscript
var receiver = new Object();
receiver.onSample = function(bytes) { trace(vfs.hexBytes(bytes)); };
var port = vfs.openMessages("samples", ["app.sample", 1, 47, "onSample"]);
port.send("app.sample", 1, [42]);
port.pump(receiver);
port.close();
```

## См. также

[vfs](vfs.md) · [vfs.publishMessages](vfs.publishMessages.md) · [vfs.hexBytes](vfs.hexBytes.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_OPEN_MESSAGES.ru.md)

# vfs.localChannel

[English](../en/vfs.localChannel.md)

Создаёт локальную типизированную очередь для параметра вызова Limbo. Партнёр получает её в пользование на время вызова.

## Синтаксис

```actionscript
vfs.localChannel(shape:String, slots:Number, [names:Array]):Object
```

## Параметры

- `shape` — Компактная схема элемента канала, например i для int, s для string или (is) для записи из двух полей.
- `slots` — Точное целое число 0–8. Ноль выбирает синхронную встречу.
- `names` — Необязательный плотный список 1–8 различных имён полей UTF-8 для схемы записи. Укажите по имени на каждое непосредственное поле.

## Результат и поведение

Возвращает очередь владельца. Неблокирующая отправка сообщает принятие, а чтение пустой очереди возвращает undefined. Неверная схема или вместимость отклоняется до использования.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var queue = vfs.localChannel("i", 1);
queue.send(42, channel.NOWAIT);
trace(queue.recv(channel.NOWAIT)); // 42
queue.close();
```

## См. также

[vfs](vfs.md) · [vfs.resultChannel](vfs.resultChannel.md) · [vfs.chan](vfs.chan.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/ASINC_LOCAL_CHANNEL.ru.md)

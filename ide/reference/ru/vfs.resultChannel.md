# vfs.resultChannel

[English](../en/vfs.resultChannel.md)

Создаёт конец владельца для возврата типизированного канала из экспортированного метода. Сессия передаёт вызывающему противоположный конец.

## Синтаксис

```actionscript
vfs.resultChannel(elementType:String, slots:Number):Object
```

## Параметры

- `elementType` — Схема копируемого элемента без внешних скобок кортежа, например i, s, b или a[s]. Должна совпадать с объявленным chan of T.
- `slots` — Точное целое 0–8 в каждом направлении. Ноль выбирает синхронную встречу.

## Результат и поведение

Создание не выполняет передачу Styx. Первый успешный возврат связывает публикацию с fid результата. Повторный возврат закрытого или переданного конца отклоняется.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var endpoint = vfs.resultChannel("i", 1);
var seeded = endpoint.send(21, channel.NOWAIT);
trace(seeded);
endpoint.close();
```

## См. также

[vfs](vfs.md) · [vfs.localChannel](vfs.localChannel.md) · [vfs.publishObject](vfs.publishObject.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_RESULT_CHANNEL.ru.md)

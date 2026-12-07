# vfs.srecord

[English](../en/vfs.srecord.md)

Проверяет закодированную запись UniBus или собирает её из тега и байтов тела. Метод bytes у полного представления копирует транспортные байты.

## Синтаксис

```actionscript
vfs.srecord(bytes:Array):Object
vfs.srecord(tag:Number, body:Object):Object
```

## Параметры

- `bytes` — Полный закодированный кадр в форме с одним аргументом.
- `tag` — Числовой тег схемы в форме с двумя аргументами. Используйте тег, согласованный для направления и порта.
- `body` — Массив байтов или SRecordData с телом записи.

## Результат и поведение

Декодирование проверяет длину, контрольные суммы и тег. При передаче учитывайте ограничения размера и схемы конкретного порта.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var body = vfs.srecordData([0, 255]);
var framed = vfs.srecord(12, body);
var copied = vfs.srecord(framed.bytes());
trace(copied.bytes().length);
```

## См. также

[vfs](vfs.md) · [vfs.srecordData](vfs.srecordData.md) · [vfs.pack](vfs.pack.md) · [vfs.openMessages](vfs.openMessages.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/UNIBUS_SRECORD.ru.md)

# vfs.srecordData

[English](../en/vfs.srecordData.md)

Создаёт представление тела из массива байтов. Тело можно вложить в другую запись или добавить тег для построения полной S-записи.

## Синтаксис

```actionscript
vfs.srecordData(bytes:Array):Object
```

## Параметры

- `bytes` — Плотный Array точных значений байтов 0–255.

## Результат и поведение

Представление владеет копией байтов. Его метод bytes возвращает самостоятельный массив.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var body = vfs.srecordData([0, 255]);
trace(vfs.hexBytes(body.bytes())); // 00ff
```

## См. также

[vfs](vfs.md) · [vfs.srecord](vfs.srecord.md) · [vfs.pack](vfs.pack.md) · [vfs.hexBytes](vfs.hexBytes.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/UNIBUS_SRECORD.ru.md)

# vfs.pack

[English](../en/vfs.pack.md)

Кодирует локальное значение или использует существующую S-запись в виде полного кадра или представления тела.

## Синтаксис

```actionscript
vfs.pack(value:Object, [flags:Number]):Object
```

## Параметры

- `value` — Значение AS, полная SRecord или представление SRecordData.
- `flags` — Необязательные флаги кодека. SRECORD выбирает полный кадр, SRECORD_DATA — представление тела, COPY сохраняет снимок поддерживаемых живых данных.

## Результат и поведение

По умолчанию возвращается полная SRecord. Лимит кадра этой операции — 8192 байта. Упакованная ссылка может удерживать аренду в текущей паре.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var record = vfs.pack("OK");
trace(vfs.unpack(record)); // OK
```

## См. также

[vfs](vfs.md) · [vfs.unpack](vfs.unpack.md) · [vfs.srecord](vfs.srecord.md) · [vfs.srecordData](vfs.srecordData.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_PACK_VAL.ru.md)

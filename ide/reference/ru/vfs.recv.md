# vfs.recv

[English](../en/vfs.recv.md)

Прочитать одну запись из основной очереди парного ролика.

## Синтаксис

```actionscript
vfs.recv([flags:Number = 0]):Object
```

## Параметры

- `flags` — По умолчанию выдаёт декодированное значение. [SRECORD](channel.SRECORD.md) выбирает полную запись, [SRECORD_DATA](channel.SRECORD_DATA.md) — её тело. Эти флаги несовместимы друг с другом.

## Результат и ошибки

Немедленно возвращает очередное значение или представление записи. Если сообщения нет, возвращает `undefined`. Используйте [ready](vfs.ready.md) перед чтением, если нужно отличить поставленное в очередь `undefined` от пустой очереди. Неверные флаги отклоняются до извлечения.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

[vfs.ready](vfs.ready.md) · [vfs.send](vfs.send.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_CHAN_RECV.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_channel.c)

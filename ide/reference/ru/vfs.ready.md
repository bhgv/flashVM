# vfs.ready

[English](../en/vfs.ready.md)

Проверить наличие сообщения в основной очереди парного ролика.

## Синтаксис

```actionscript
vfs.ready():Boolean
```

## Результат и ошибки

Возвращает `true` при наличии любой полной записи, включая значения false, null или undefined. Проверяет локальную готовность и оставляет запись в очереди. Для чтения вызовите [recv](vfs.recv.md).

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Вызывающий печатает одно ожидающее сообщение, если другая сторона поставила его в очередь.

```actionscript
if (vfs.ready()) {
    trace(vfs.recv());
}
```

[vfs.recv](vfs.recv.md) · [vfs.send](vfs.send.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_CHAN_READY.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_channel.c)

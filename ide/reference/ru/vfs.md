# vfs

[English](../en/vfs.md)

Работает с подключённой сессией Styx парного ролика FlashVM. У сессии есть рабочий каталог, обычные файловые операции, разрешённые вызовы RPC и обмен сообщениями.

## Результат и ошибки

Используйте [open](vfs.open.md) для файла с удерживаемым fid и байтовой позицией. [Read](vfs.read.md) и [write](vfs.write.md) выполняют одну передачу по явному смещению. [Chan](vfs.chan.md) открывает участника именованного канала. [Status](vfs.status.md) описывает подключение или открытый билет запуска.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

[styxRpc](styxRpc.md) · [fs](fs.md) · [vfs.attr](vfs.attr.md) · [vfs.exec](vfs.exec.md) · [vfs.opendir](vfs.opendir.md) · [vfs.mkdir](vfs.mkdir.md) · [vfs.rm](vfs.rm.md) · [styxRpc.cd](styxRpc.cd.md) · [styxRpc.pwd](styxRpc.pwd.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_DEFAULT.ru.md) · [Реализация](../../../flashVM/src/styxrpc/player_services.c)

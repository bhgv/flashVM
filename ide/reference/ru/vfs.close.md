# vfs.close

[English](../en/vfs.close.md)

Закрыть билет именованного запуска и освободить сохранённое состояние.

## Синтаксис

```actionscript
vfs.close(token:Number):Boolean
```

## Параметры

- `token` — Точный положительный токен от [launch](vfs.launch.md) в той же привязке.

## Результат и ошибки

Возвращает `true` после освобождения местного билета и закрытия его fid. Ожидающий запуск получает запрос отмены при clunk. Неизвестные или уже закрытые токены недопустимы. У обычного файлового объекта есть собственный `file.close()`.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

[vfs.launch](vfs.launch.md) · [vfs.status](vfs.status.md) · [vfs.open](vfs.open.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_SESSION.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_launch.c)

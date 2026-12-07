# vfs.moduleInfo

[English](../en/vfs.moduleInfo.md)

Читает необязательное описание модуля, представленного проверенным прокси.

## Синтаксис

```actionscript
vfs.moduleInfo(proxy:Object):Object
```

## Параметры

- `proxy` — Действующий проверенный прокси модуля из текущего контекста.

## Результат и поведение

Возвращает независимый снимок с name, source и symbol или undefined, если партнёр не опубликовал описание. Чужой или выгруженный прокси и неверный ответ приводят к ошибке. Чтение может ждать партнёра.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

Смонтируйте пример типизированного модуля Limbo как /mounted/peer.dis. Экспорт magnitude имеет сигнатуру fn(int): int.

```actionscript
var proxy = vfs.loadModule("/mounted/peer.dis", ["magnitude"]);
var info = vfs.moduleInfo(proxy);
if (info) { trace(info.name); }
vfs.unload(proxy);
```

## См. также

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.unload](vfs.unload.md) · [vfs.publishObject](vfs.publishObject.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_VFS_MODULEINFO.ru.md)

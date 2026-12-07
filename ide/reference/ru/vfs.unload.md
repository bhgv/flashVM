# vfs.unload

[English](../en/vfs.unload.md)

Закрывает проверенный прокси модуля и освобождает его аренду сессии. Ранее извлечённые методы разделяют состояние закрытия.

## Синтаксис

```actionscript
vfs.unload(module:Object):Boolean
```

## Параметры

- `module` — Проверенный прокси из текущего контекста, полученный через loadModule или проверенную загрузку файла.

## Результат и поведение

Первое закрытие возвращает true, повторное false. Возвращённые каналы владеют своей арендой отдельно. Закрытие может ждать подтверждения Styx.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

Смонтируйте пример типизированного модуля Limbo как /mounted/peer.dis. Экспорт magnitude имеет сигнатуру fn(int): int.

```actionscript
var proxy = vfs.loadModule("/mounted/peer.dis", ["magnitude"]);
trace(vfs.unload(proxy)); // true
trace(vfs.unload(proxy)); // false
```

## См. также

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.resultChannel](vfs.resultChannel.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_UNLOAD.ru.md)

# vfs.unpackSparse

[English](../en/vfs.unpackSparse.md)

Восстанавливает разреженный нативный Array из логической длины и типизированных пар индекс–значение.

## Синтаксис

```actionscript
vfs.unpackSparse(value:Array):Array
```

## Параметры

- `value` — Массив [длина, пары] с длиной 0–2147483647 и не более чем 2048 двухэлементными парами. Индексы уникальны, возрастают и меньше длины.

## Результат и поведение

Возвращает отдельный локальный Array указанной длины. Пропущенные ячейки остаются пустыми. Неверная форма приводит к ошибке до выдачи результата.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var tuple = [6, [[3, "ready"]]];
var restored = vfs.unpackSparse(tuple);
trace(restored.length); // 6
trace(restored[3]); // ready
```

## См. также

[vfs](vfs.md) · [vfs.packSparse](vfs.packSparse.md) · [vfs.unpack](vfs.unpack.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_UNPACK_SPARSE.ru.md)

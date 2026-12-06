# styxTerminal.bidir

[English](../en/styxTerminal.bidir.md)

Проверить, предоставил ли текущий запуск объект двунаправленного терминала.

## Синтаксис

```actionscript
styxTerminal.bidir:Boolean
```

## Результат и ошибки

Парный плеер устанавливает `bidir` в `true` при создании объекта. Перед чтением свойства проверьте наличие объекта. Доставка зависит от разрешения на передачу у получателя. Текущее состояние видно по результатам [send](styxTerminal.send.md) и [recv](styxTerminal.recv.md).

## Доступность

Расширение FlashVM для парного двунаправленного терминала. Входной и выходной каналы штатного приложения Limbo предоставляет UniBus.

## Пример

Двунаправленный запуск выведет `true`.

```actionscript
if (styxTerminal) {
    trace(styxTerminal.bidir);
}
```

[styxTerminal](styxTerminal.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_PLAYER.ru.md) · [Реализация](../../../flashVM/src/styxrpc/player_terminal.c)

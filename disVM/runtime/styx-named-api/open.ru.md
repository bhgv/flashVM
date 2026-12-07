# Styxnamed.open

[English](open.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_record.b) · [Руководство](../STYX-NAMED-VALUES.ru.md)

```limbo
open: fn(target: string): ref RecordPort;
```

Загрузите и инициализируйте `Styxnamed` в общей сессии Styx. Абсолютный
`target` открывает именованную встречу с нулевой ёмкостью. В FlashVM этому
соответствует `vfs.chan(path)`. Пустой `target` создаёт растущую частную
очередь. Передайте 48 шестнадцатеричных цифр из `port.token`, чтобы открыть
собственный fid частного канала. То же значение принимает `new Channel(token)`
в ActionScript. Режим приёма по умолчанию — `MixedRecords`.

При успехе возвращается собственный порт. Регистрация может ждать
обращений к VFS и завершается до подключения второго участника.
Отказ при открытии пути или сбой I/O вызывают исключение Limbo.
Выполняйте операции порта последовательно и закрывайте его после работы.

```limbo
port := named->open("/jobs");
job := port.recv();
port.close();
```

[RecordPort.send](record_send.ru.md) · [RecordPort.recv](record_recv.ru.md) · [Пример безымянной очереди](../../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.ru.md)

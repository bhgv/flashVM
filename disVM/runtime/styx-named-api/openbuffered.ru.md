# Styxnamed.openbuffered

[English](openbuffered.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_port.b) · [Руководство](../STYX-NAMED-VALUES.ru.md)

```limbo
openbuffered: fn(path: string, slots: int): ref Port;
```

Загрузите `styxnamed.dis` в пространстве имён парной DisVM и вызовите
`init()`. Передайте канонический абсолютный `path` в каталоге с правом
записи и прохода и число слотов от 1 до `Styxnamed->Maxslots` (8).
Второй участник указывает тот же путь и ту же ёмкость.

При успехе возвращается собственный `ref Port` с управляющим fid на
чтение и запись. Неверная ёмкость, конфликт пути или сбой I/O
вызывают исключение Limbo. Вызов может ждать ответы Styx и возвращается
сразу после регистрации. Операции одного Port выполняйте последовательно.
Чтобы закрыть своё участие, вызовите `port.close()`. Последнее закрытие
освобождает кадры очереди и удерживаемые ими ячейки.

```limbo
port := named->openbuffered("/jobs", 2);
port.sendvalue(ref Message.Data(codec->text("queued")));
port.close(); # Другой открытый порт может прочитать кадр из очереди.
```

[`Port.sendvalue`](sendvalue.ru.md) · [`Port.recvvalue`](recvvalue.ru.md) · [Полный пример FlashVM и Limbo](../../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.ru.md)

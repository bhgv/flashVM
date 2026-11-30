# Styxnamed.openrecord

[English](openrecord.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_record.b) · [Руководство](../STYX-NAMED-VALUES.ru.md)

```limbo
openrecord: fn(path: string, slots, mode: int): ref RecordPort;
```

Загрузите и инициализируйте `Styxnamed` в пространстве имён пары.
Передайте канонический абсолютный `path` и ёмкость. Ноль выбирает
встречу, от 1 до 8 полных кадров составляют FIFO. Участники одного
пути указывают одинаковую ёмкость. Регистрация может ждать ответы
Styx и завершается до подключения второго участника.

`mode` задаёт локальный результат [recv](record_recv.ru.md) по умолчанию.
`MixedRecords` выдаёт распакованные значения, `RawRecords` полные
записи, `ByteRecords` тела. [Send](record_send.ru.md) передаёт полную
S-запись во всех режимах. Отказ пути, ёмкости или режима, а также
сбой I/O вызывают исключение Limbo.

Порт владеет отдельным fid. Выполняйте вызовы последовательно и
завершайте участие через `close()`. Последний участник освобождает
непрочитанные записи и их удержания. Полученное представление
ссылки сохраняет собственную аренду.

```limbo
port := named->openrecord("/jobs", 2, Styxnamed->MixedRecords);
port.send(ref RecordMessage.Textval("queued"));
packet := port.recv(Styxnamed->RawRecords);
port.close();
```

[Парный сценарий FIFO](../../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.ru.md)

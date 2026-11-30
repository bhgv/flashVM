# RecordPort.recv

[English](record_recv.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_record.b) · [Руководство](../STYX-NAMED-VALUES.ru.md#байтовые-кадры)

```limbo
record := port.recv();
body := port.recv(Styxnamed->ByteRecords);
```

Читает старейшую S-запись из открытого `ref RecordPort` в парном
пространстве имён. При пустой очереди вызов ждёт писателя. Выполняйте
операции на одном порту последовательно.

| Режим | Результат |
| --- | --- |
| Опущен или `DefaultRecords` | Режим, выбранный при открытии |
| `MixedRecords` | Распакованный вариант `RecordMessage` с подключёнными живыми ссылками |
| `RawRecords` | `RecordMessage.Framed` с полной проверенной записью |
| `ByteRecords` | `RecordMessage.Bytes` с проверенным телом и исходной схемой |

Хостовый компилятор Limbo подставляет опущенный режим. Явный режим
распространяется только на текущий вызов. Неверный режим вызывает
исключение до чтения. Закрытый порт, неверный кадр или сбой I/O
вызывают исключение Limbo. Закрывайте полученные ссылки после использования.

[RecordPort.send](record_send.ru.md) · [Формат S-записей](../../../flashVM/doc/UNIBUS_SRECORD.ru.md)

# Port.send

[English](port_send.md) · [Объявление](../../module/styxnamed.m#L66) · [Реализация](../../limbo/styxnamed_port.b#L68) · [Байтовые кадры](../STYX-NAMED-VALUES.ru.md#байтовые-кадры)

```limbo
port.send(frame: array of byte)
```

Отправляет один полный непустой кадр Styxnamed длиной до 65 536 байтов
через открытый `ref Port` в парном пространстве имён. Массив остаётся
у вызывающего. Метод возвращается, когда кадр принял читатель или
буфер. В полном FIFO отправка ждёт место. Возвращаемого значения нет.
Неверный размер, отклонённый дескриптор, закрытый порт или сбой I/O дают исключение Limbo.
Выполняйте операции на одном порту последовательно.

```limbo
port.send(array[] of {byte Styxnamed->Text, byte 'O', byte 'K'});
```

Для готового `ref Message` прежнего формата используйте [packlegacy](packlegacy.ru.md).
В едином формате значения принимает [RecordPort.send](record_send.ru.md).

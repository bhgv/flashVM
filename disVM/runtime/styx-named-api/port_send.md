# Port.send

[Русский](port_send.ru.md) · [Declaration](../../module/styxnamed.m#L66) · [Implementation](../../limbo/styxnamed_port.b#L68) · [Byte frame guide](../STYX-NAMED-VALUES.md#byte-frames)

```limbo
port.send(frame: array of byte)
```

Send one complete, nonempty Styxnamed message frame of up to 65,536
bytes on the open `ref Port` in the paired namespace. The caller
owns the array. This method returns after a reader accepts the frame or
a buffered port queues it. A full FIFO waits for space. The call
returns no value. An invalid extent, a rejected descriptor, a closed port or I/O failure raises
a Limbo exception. Serialize operations on this port.

```limbo
port.send(array[] of {byte Styxnamed->Text, byte 'O', byte 'K'});
```

Use [packlegacy](packlegacy.md) to frame a legacy `ref Message`.
On unified ports, [RecordPort.send](record_send.md) accepts typed values directly.

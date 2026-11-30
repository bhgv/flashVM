# Styxnamed.openrecord

[Русский](openrecord.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md)

```limbo
openrecord: fn(path: string, slots, mode: int): ref RecordPort;
```

Load and initialize `Styxnamed` in the paired namespace. Pass a canonical
absolute `path` and a capacity of zero for rendezvous or 1–8 complete
frames for a FIFO. All participants of one path agree on the capacity.
Enrollment can wait for Styx I/O and returns without waiting for another
participant.

`mode` selects the local default for [recv](record_recv.md). Use
`MixedRecords` for decoded values, `RawRecords` for complete records or
`ByteRecords` for bodies. [Send](record_send.md) uses the same complete
S-record format in all modes. A refused path, capacity or mode, or a
failed I/O operation raises a Limbo exception.

The returned port owns one independent fid. Serialize calls on it and
end participation with `close()`. The last participant releases unread
records and their pins. A received inspection view keeps its own
reference lease.

```limbo
port := named->openrecord("/jobs", 2, Styxnamed->MixedRecords);
port.send(ref RecordMessage.Textval("queued"));
packet := port.recv(Styxnamed->RawRecords);
port.close();
```

[Paired FIFO scenario](../../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)

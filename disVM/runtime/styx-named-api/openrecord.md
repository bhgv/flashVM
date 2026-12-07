# Styxnamed.openrecord

[Русский](openrecord.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md)

```limbo
openrecord: fn(target: string, slots, mode: int): ref RecordPort;
```

Load and initialize `Styxnamed` in the paired namespace.

| `target` | Operation and `slots` |
| --- | --- |
| Absolute path | `0` for rendezvous, `1` to `8` messages for a FIFO. Participants agree on capacity. |
| Empty string | Create a private queue. `0` permits growth, a positive `int` sets the message count. |
| 48 lowercase hex digits | Join by token. The channel keeps its current capacity. |

Enrollment waits for Styx I/O and returns before a peer has to join. A private
port exposes its capability in `token`. Keep the initial port open until its
peer joins. Private `close()` confirms retirement through an ordinary file
write and releases the FD reference.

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

[Paired FIFO scenario](../../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md) · [Private FIFO](../../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.md)

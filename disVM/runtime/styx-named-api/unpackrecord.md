# Styxnamed.unpackrecord

[Русский](unpackrecord.ru.md) · [Declaration](../../module/styxnamed.m) · [Carriers](../STYX-NAMED-VALUES.md) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
unpackrecord(wire: array of byte): ref RecordMessage
```

Load and initialize Styxnamed. Supply one complete carrier frame of at most 8192 bytes. The function redeems tickets within the current pair and attaches independent references before retiring the receive fid. Returns `Typed` for a known Styxnamed value, `Bytes` for tag 12 and `Framed` for inspection. Bad framing, stale references and replayed tickets raise. Close adopted references after use.

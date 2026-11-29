# Port.sendval

[Русский](sendval.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m#L74) · [Implementation](../../limbo/styxnamed.b#L419)

```limbo
Port.sendval(message: ref Message)
```

Send one typed message on the open port. Data is encoded before any transport write. Shared borrows a live Cell lease until a reader or a FIFO slot accepts it. Intrefdata borrows the exact validated legacy descriptor. Modref forwards the current [module reference](../STYX-MODULE-REFS.md) with its original scope and access mode. Keep the reference open during the call. Success returns after delivery to a reader or admission to a [buffer slot](openbuffered.md). Invalid data or I/O failure raises an exception. Serialize calls on a port.

```limbo
port.sendval(ref Message.Data(codec->text("ready")));
```

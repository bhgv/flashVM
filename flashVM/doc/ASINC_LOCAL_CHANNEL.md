# vfs.localChannel(shape, slots, names)

[Русский](ASINC_LOCAL_CHANNEL.ru.md) · [VFS in tasks](ASINC_VFS.md) ·
[Implementation](../src/styxrpc/channel_local.c)

Call `vfs.localChannel(shape, slots[, names])` or `os.localChannel(shape, slots[, names])`
on the main context or in a detached task in the stock paired player with a hosted argument bus. It creates a local
channel for a compiled Limbo parameter. The remote method's schema
determines the element type. For example, use `"i"` for `chan of int`
and `"s"` for `chan of string`. The slot count is an integer from 0 to 8,
where zero gives a rendezvous. An invalid shape or slot count fails with
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). An allocation failure returns [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).

With an ADT shape such as `"(is)"`, pass `["sequence", "text"]` as the optional third argument. The factory copies the dense Array of 1–8 distinct UTF-8 identifiers in declaration order. Each name contains 1–63 bytes. The reserved name `__proto__` and a count different from the number of direct fields fail creation. This channel accepts Objects with own fields or exact dense Arrays. A received value becomes an Object with those field names. AS2 View can supply the shape and names via [`Packet.channel(slots)`](../../compiler/as2/view/LIMBO-CHANNEL.md).

The returned object belongs to the current context. `send(value, channel.NOWAIT)` attempts a
local enqueue and returns whether it succeeded. `recv(channel.NOWAIT)` consumes
an element or returns `undefined` for an empty queue. `close()` retires
the whole queue and can be called repeatedly. While a DisVM call has the
queue on loan, its operations go through the reverse scope of that call.
The call retires the loan before local use resumes. It may wait for the
peer. The main FlashVM context serves reverse Styx requests while a detached task waits.

The [AS worker fixture](../tests/styxrpc/peer-asinc-scope-worker.as)
seeds one slot, passes the queue to a Dis method and reads the reply from
the Dis-owned channel. Use [`vfs.chan(path)`](ASINC_VFS.md) to open a
named exchange with dynamic values.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->

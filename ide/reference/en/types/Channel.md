# Channel

[Русский](../../ru/types/Channel.md)

`new Channel([capacity])` creates an anonymous FIFO. With an attached
Styx channel service, `send` can carry values and live `ref` operands in
one UniBus S-record.

`new Channel(token)` joins the same queue on the current session.
Delegate `port.token` and wait for the other participant to join before
closing the original. Capacity counts messages. Omit it or use zero for
a growing queue. The last close discards unread messages.

## Availability

FlashVM 0.2013 and later in a paired Styx session. A context without that
service uses the local adapter installed by `fvm_extensions_install`.

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Channel.waitDirections](Channel.waitDirections.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)

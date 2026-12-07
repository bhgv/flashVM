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

FlashVM 0.2013 in paired Styx sessions and 0.2014 in the [standalone player with the Styx SDK](../../../../flashVM/doc/STYX_RPC_LOCAL_CHANNELS.md).
Since 0.2015 ordinary Linux64 builds provide the service from workspace
sources. Anonymous channels require Styx. The UniBus `L` limit is 16 MiB.

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Channel.waitDirections](Channel.waitDirections.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)

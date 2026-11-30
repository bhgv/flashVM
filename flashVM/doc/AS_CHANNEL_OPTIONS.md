# Channel flags in ActionScript

[Русский](AS_CHANNEL_OPTIONS.ru.md) · [Channel objects](ACTIONSCRIPT_EXTENSIONS.md) · [Native channels over StyxRPC](STYX_RPC_CHANNELS.md)

Use the same two methods for a blocking operation and a readiness probe.

| Call | Result in readiness mode |
| --- | --- |
| `port.send(value, channel.NOWAIT)` | `true` after acceptance or `false` if the port cannot accept the value now. |
| `port.recv(channel.NOWAIT)` | The accepted value or `undefined` if no value is ready. |

The optional flag is a Number. Omit it or pass `0` to select the port's
default. `channel.NOWAIT` selects readiness mode where supported. Unknown flags,
non-numeric flags and extra arguments raise an argument error before the
channel operation. Readiness mode can report an empty channel with the same
value as a transmitted `undefined`. Use a record if you need to distinguish them.

| Port | Default when the flag is omitted | Readiness support |
| --- | --- | --- |
| `channel.create()` and leased typed channels | Wait for space, an element or a rendezvous peer. File channels report EOF when a blocking read cannot return a record. | Yes. A remote readiness request still completes a Styx exchange. |
| Owner-local typed channels, result endpoints, mailboxes, `styxTerminal` | Check for immediate acceptance or a ready element. | Yes. Typed channels use their element schema. The terminal exchanges counted frame strings. |
| `vfs.chan(path)` and `os.chan(path)` | Wait for a matched operation. | Passing `channel.NOWAIT` raises an argument error. |

```actionscript
var port = channel.create(1);
var accepted = port.send(42, channel.NOWAIT); // true, the slot was empty.
var value = port.recv(channel.NOWAIT);       // 42, consumes the element.
var empty = port.recv(channel.NOWAIT);       // undefined, channel stays open.
port.close();
```

Use `channel.SRECORD` or `channel.SRECORD_DATA` on a [named port](STYX_RPC_NAMED_CHANNEL.md),
[default mailbox](STYX_RPC_DEFAULT.md), or [paired byte channel](STYX_RPC_BYTE_CHANNEL.md)
to select one record view. The flags are mutually exclusive. Combine one
view flag with `channel.NOWAIT` on paths that support readiness mode.

The wait flag selects when the operation can complete. Use the
[named channel contract](STYX_RPC_NAMED_SEND.md) for explicit `ref` operands.
[Flag validation](../src/capi/channel_options.h) · [Leased channel methods](../src/styxrpc/channel_methods.c) · [Paired terminal example](../../ide/examples/paired-terminal/README.md)

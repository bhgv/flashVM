# Styx message-size negotiation

[Русский](STYX-MSIZE.ru.md) · [Hosted Styx commands](TERMINAL-LAUNCH-CLI.md) · [UniBus messages](../../lib/styxrpc/reference/custom_messages.md)

Every hosted Styx connection starts with `Tversion` and `Rversion`. The client
proposes its local maximum and the server chooses the smaller of that maximum
and its own ceiling. The client starts this exchange with 256-byte frame buffers.
It allocates for the agreed size before attaching. The same connection then
carries file and UniBus requests. Each connection negotiates independently,
including the two directions of a bidirectional carrier.

`STYX_MSIZE` sets the local ceiling for the hosted DisVM mount and server
commands, the FlashVM Styx player and the hosted C SDK server used by libstyxrpc.
Set a decimal number of bytes between 256 and 8,388,608 for the complete
message including its header. The stock clients propose 16,384 bytes when the
variable is absent. The native server's default ceiling is 16,640 bytes.
The build takes the range from `STYX_MIN_MSIZE` and `STYX_MAX_MSIZE`.
[Build-time limits](../native/src/include/styxmsize.h)

## Set a limit on each side

Open two shells with the packaged `disvm` on your PATH. Use the existing owner
and caller modules from your Styx example.

```sh
STYX_MSIZE=8388608 disvm --styx-serve-tcp 127.0.0.1 9130 -- --native-spawn owner.dis
```

```sh
STYX_MSIZE=500 disvm --styx-mount-tcp 127.0.0.1 9130 --at /peer -- --native-spawn caller.dis
```

The mount chooses 500 bytes. To test 8 MiB messages, set `STYX_MSIZE=8388608`
in both shells. A player or FlashVM device gateway can set its own value
before it opens a device connection.

## Use the effective file limit

`msize` reserves 24 bytes for headers. The resulting `iounit` is capped by a
smaller nonzero value from `Ropen` or `Rcreate`. At 500 bytes, an ordinary
file with no smaller limit can carry 476 data bytes per transfer. At 8 MiB
it can carry up to 8,388,584. An application can queue less data and accept
short replies. A transfer can hold several S-records or a prefix of one.
The configured message size and the application's record and queue limits
are independent.

For the C client, pass the desired ceiling as the existing `msize` argument
to `styxclientmountfd`, `styxclientmountphy` or `styxclientmount`. Check the
effective payload limit after opening a fid. For the original POSIX server,
call `styxsetmsize` before accepting clients. The opt-in traversal-envelope
profile keeps its own framing bounds.

The native and standalone tests run both asymmetric 500-byte cases and
transfer and compare a full 8 MiB payload window over TCP and P9MX/TCP.
[Test source](../../lib/styx/tests/message_size.c) · [C fid limit](../native/client/io-unit.md) · [POSIX server API](../native/src/tools/libstyx/MSIZE.md)

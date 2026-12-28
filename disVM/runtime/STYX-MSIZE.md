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
Set a decimal number of at least 256 bytes for the complete message including
its header. Each hosted ceiling must fit the signed I/O limit `INT_MAX`.
The session also requires buffer sizes the host can allocate with its
available memory. Stock clients propose 16,384 bytes and the native server
uses a ceiling of 16,640 bytes by default.
[Build-time limits](../native/src/include/styxmsize.h)

## Set a limit on each side

Open two shells with the packaged `disvm` on your PATH. Use the existing owner
and caller modules from your Styx example.

```sh
STYX_MSIZE=16777216 disvm --styx-serve-tcp 127.0.0.1 9130 -- --native-spawn owner.dis
```

```sh
STYX_MSIZE=500 disvm --styx-mount-tcp 127.0.0.1 9130 --at /peer -- --native-spawn caller.dis
```

The mount chooses 500 bytes. To negotiate 16 MiB, set `STYX_MSIZE=16777216`
in both shells. A player or FlashVM device gateway can set its own value
before it opens a device connection.

## Use the effective file limit

`msize` reserves 24 bytes for headers. The resulting `iounit` is capped by a
smaller nonzero value from `Ropen` or `Rcreate`. At 500 bytes, an ordinary
file with no smaller limit can carry 476 data bytes per transfer. At 16 MiB
it can carry up to 16,777,192. An application can queue less data and accept
short replies. A transfer can hold several S-records or a prefix of one.
The configured message size and the application's record and queue limits
are independent.

For the C client, pass the desired ceiling as the existing `msize` argument
to `styxclientmountfd`, `styxclientmountphy` or `styxclientmount`. Check the
effective payload limit after opening a fid. For the original POSIX server,
call `styxsetmsize` before accepting clients. The opt-in traversal-envelope
profile keeps its own framing bounds.

The native and standalone tests cover both asymmetric proposals and compare
the data in full-size transfers over TCP and P9MX/TCP.
[Test source](../../lib/styx/tests/message_size.c) · [C fid limit](../native/client/io-unit.md) · [POSIX server API](../native/src/tools/libstyx/MSIZE.md)

The TCP DisVM mount, launch server and library server use a P9MX v1 receive
window of 1 MiB per lane. Peer credit and the negotiated Styx `msize` apply
independently. The transport batches physical reads and writes while keeping
the v1 wire frames, and it accepts peers with a smaller receive window.
[P9MX implementation](../../remote_phy/mux/pump.c)

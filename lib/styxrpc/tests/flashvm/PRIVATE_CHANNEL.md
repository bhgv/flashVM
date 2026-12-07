# Private channels between ActionScript and Limbo

[Русский](PRIVATE_CHANNEL.ru.md) · [Wire protocol and C SDK](../../reference/private_channel.md) · [Limbo reference](../../../../disVM/runtime/styx-named-api/openrecord.md)

Since FlashVM 0.2015 and the matching DisVM modules, two programs on a paired
Styx session can exchange records through a FIFO with no ordinary VFS name.
The program opening the FIFO passes its token over an existing connection.
Anyone with the token and access to the same registry can send and receive on
the queue. Keep one fid open until the other program joins.

## Open and exchange

In the [ActionScript movie](private-channel_pair.as), `new Channel(1)` reserves
space for one complete message. The movie sends `outgoing.token` on its
existing named `/private-sync` port. It receives a different token for the
return direction and opens it with `new Channel(returnToken)`.

The [Limbo program](private-channel_pair.b) loads `Styxnamed` and `Styxvalue`.
It opens the token with `named->open(flashToken)`, constructs the return port
with `named->openrecord("", 1, Styxnamed->MixedRecords)` and sends
`outgoing.token` to the movie.

The movie sends `[ref owner[0], text]` as one message. `text` is 1 MiB of
ASCII. Limbo uses `RecordMessage.Typed` and `Message.Mixed` to read the two
fields. `Field.Shared` supplies the live `Cell`; `Field.Data` holds the copied
text. `cell.set(...)` updates the original AS array slot. Limbo sends back the
same two fields. The movie writes `81` through the returned reference, which
Limbo reads after closing its incoming channel. The cell lease and channel
membership have separate lifetimes.

## Run the two processes

From the repository root, use a hosted DisVM build with the project's Limbo
compiler and the FlashVM Styx player built for the same checkout. Set `TOOLS`
to the build root containing the `as2`, `fir` and `linker` directories. Set
`DIS` to the native DisVM build directory and `PLAYER` to the paired player.

```sh
python3 lib/styxrpc/tests/flashvm/mixed_pair.py \
  --source disVM --runtime "$DIS/disvm" --limbo "$DIS/own-limbo/limbo_dis" \
  --player "$PLAYER" --as2 "$TOOLS/as2/view/as2_viewc" \
  --fir "$TOOLS/fir/fir1" --fir-opt "$TOOLS/fir/fir1_opt" \
  --swl "$TOOLS/linker/swl" --private-channel --tcp
```

Expect `PASS native private-channel RPC paired VMs` and
`PASS Dis application completed`. Add `--jit` to run both engines in JIT mode.
Omit `--tcp` to run over a delegated Unix socket pair. The check verifies the
large record in both directions, token expiry after the last close, and
termination of a movie whose [worker](private-channel_wait.as) is blocked in
`recv()` when DisVM disconnects. The SDK's [C regression](../named_peer_private.inc)
compares every byte of a separate 8 MiB payload.

Each record obeys the UniBus `L` limit of 16 MiB. The underlying Styx connection
can use smaller negotiated messages. A blocked operation fails on disconnect.
Close each fid when done, and close decoded cells when you no longer need them.

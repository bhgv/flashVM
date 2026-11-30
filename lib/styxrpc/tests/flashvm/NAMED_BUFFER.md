# Send live refs through a named FIFO

[Русский](NAMED_BUFFER.ru.md) · [FlashVM port](../../../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.md) · [Limbo port](../../../../disVM/runtime/styx-named-api/openbuffered.md) · [C enrollment](../../reference/named_open_buffered_until.md)

A named FIFO lets a sender finish after enqueueing a complete frame.
Cell references transfer with the frame, so a sender can close its port
and source lease before the receiver runs. Keep another participant
enrolled while messages are still needed.

## FlashVM and Limbo

1. The [Limbo runner](named-buffer_pair.b) opens two data ports with two
   slots each. It first checks that `packlegacy` produces a three-byte
   text frame. Passing it through `send`, `recv` and `unpacklegacy` restores
   the typed message. A separate rendezvous port provides checkpoints and orders
   the closes and reads. The runner uploads the compiled SWF.
2. The [ActionScript entry point](named-buffer_pair.as) queues `ref 2` in
   the first slot and a Table with a live nested Array slot in the second.
   Two names refer to the same Array and the Table links to itself. FlashVM
   closes the sending port and signals Limbo on the checkpoint port.
3. Limbo enqueues a shared String and a copied String in the reverse
   direction. It closes both the writer and the issuer's cell fid before
   signalling that the queue is ready. ActionScript adopts the cell into
   an own member, reads the second message, and closes its reading port.
4. Limbo takes the two incoming frames in order and opens the structured
   one as a Table. It closes the data port, writes through `alias[0]` and
   confirms that `items[0]` has the same value. ActionScript reads its
   own original variable and reports `retained|next|changed in Dis`.

5. The default no-profile rendezvous exchanges typed values in both
   directions. A Limbo loopback forwards the body then the complete
   frame through ordinary `send` before receiving the same text as a
   typed value.

## Standalone C SDK

The [C client](named_buffer_sdk.c) opens two buffered data ports against
[the Limbo program](named-buffer_sdk.b) and checks that a conflicting
capacity is refused. Each side creates a cell, enqueues its descriptor,
and closes the source cell and writer before notifying the other side.
The reader attaches an independent cell fid, closes its port and then
checks the cell value. The C reader also replaces the value after closing
the port. The provider closes the name and any unread messages after
the last participant retires.

The same fixture forwards exact module references in both directions.
DisVM reads C-owned `big` and `string` exports. The C client mutates an
exported DisVM Int32 and checks that readonly or replaced exports refuse
writes or reuse of their obsolete Qid.

Use a hosted StyxRPC build configured with DisVM and the FlashVM player.
CTest runs both programs with the interpreter and JIT over Unix
streams and TCP. The standalone SDK tests also run without a player.

```sh
ctest --test-dir <build> -R 'named-buffer|^styxrpc-named-(cell|peer)$' --output-on-failure
```

Expected markers are `PASS native named-buffer RPC paired VMs`,
`PASS C SDK named FIFO lease transfer` and
`PASS DisVM named FIFO lease transfer`.

[Wire format and ordering](../../reference/named_channel.md#buffered-enrollment) · [Typed byte carrier](../../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.md)

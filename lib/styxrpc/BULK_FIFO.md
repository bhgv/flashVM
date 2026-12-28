# Dedicated local data FIFO

[Русский](BULK_FIFO.ru.md)

The hosted SDK opens an independent byte stream for an accepted bulk transfer
when both UniBus owners live in the same process. Multiple streams can share
one control port. Each gets its own nonblocking Unix socket pair. The kernel
buffer applies backpressure to its producer while other pipes and UniBus keep
moving. The declared byte count is 64-bit. The SDK keeps only the endpoint
state and the kernel's streaming buffers.

1. Authorize the ID and exact byte count with [create](reference/bulk_fifo_create.md).
   Give the two owners their respective endpoints, using a distinct ID for each
   exchange. Register the [receive callback](reference/bulk_fifo_control_recv.md)
   for `styxrpc.bulk.control` v1. With multiple offers on one port, look up the
   endpoint by ID before dispatching.
   [The fixture](tests/bulk_fifo.c) shows this using real UniBus ports.
2. [Step](reference/bulk_fifo_step.md) on the sender's control owner to queue
   OFFER. On receipt the receiver creates the socket pair and queues ACCEPT.
   The application's existing UniBus loop flushes and receives these records.
   A full control queue preserves the pending action for the next step.
3. On the data workers use [send](reference/bulk_fifo_send.md) and
   [recv](reference/bulk_fifo_recv.md). Advance each payload cursor by `used`.
   [Wait](reference/bulk_fifo_wait.md) on its FIFO when the kernel would block.
   Wake the control owner when the worker reaches the declared byte count or
   reports an error. Step again to send FINISH and DONE. The sender ends the
   write direction before FINISH. The receiver checks the exact byte count
   and EOF before DONE. Use the final control result before publishing a
   staged destination.
4. To stop a transfer use [cancel](reference/bulk_fifo_cancel.md). The data
   worker wakes and the control owner queues ABORT. After workers and control
   callbacks finish, [close](reference/bulk_fifo_close.md) both endpoints.
   Do the same cleanup if the control port is lost.

Enable `STYXRPC_HOSTED` and link `StyxRpc::launch`. The test streams distinct
multi-megabyte payloads in both directions on one UniBus port, checks an
independent named RPC while a FIFO is full and exercises empty and cancelled
exchanges. Run it with `ctest -R styxrpc-bulk-fifo --output-on-failure` in the
hosted SDK build.

[Wire protocol](BULK_CONTROL.md)

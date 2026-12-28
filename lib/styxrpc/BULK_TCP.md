# Dedicated TCP data streams

[Русский](BULK_TCP.ru.md)

The Linux C SDK can move large payloads on one-shot TCP connections. UniBus
uses the `styxrpc.bulk.tcp.tls` version 1 message type for the 29-byte control
records. It carries the offer, the receiving port and the final outcome.
Each accepted transfer has its own TCP connection and worker at each end.
A blocked stream leaves the control port and other transfers available.

Both endpoints use OpenSSL with TLS 1.3 and a fresh shared 32-byte key.
The host supplies this key over its existing trusted setup and configures the
receiver's bind address and the sender's numeric destination address. Keep the
key out of the UniBus records and use a different key for every attempt.
Each side authorizes the same nonzero transfer ID and exact unsigned 64-bit
byte count. The receiver opens an ephemeral port after the matching offer.
The payload callbacks run after TLS authenticates the connection.

## Use the SDK

1. Configure the standalone SDK with `-DSTYXRPC_HOSTED=ON -DSTYXRPC_BULK_TLS=ON`.
   Use Linux and OpenSSL 1.1.1 or later with TLS 1.3 and external PSK support.
   Link `StyxRpc::bulk_tcp` and the existing owner targets `StyxRpc::launch`
   for the client and `StyxRpc::serve` for the provider. The option defaults
   to off. Both ends must implement this SDK profile.
2. [Create](reference/bulk_tcp_create.md) one endpoint per transfer on each
   process. Supply a producer for the process sending the bytes and a consumer
   for the process receiving them. A provider can be a producer. Use the
   callback state for streaming file positions or similar cursors.
3. Register [the control callback](reference/bulk_tcp_control_recv.md) on the
   existing UniBus port for `STYXRPC_BULK_TCP_TYPE` and
   `STYXRPC_BULK_TCP_VERSION`. When several transfers share a port, decode the
   ID and forward only to its authorized endpoint. [Step](reference/bulk_tcp_step.md)
   on the port owner and keep driving the existing message loop. Wake the
   owner again on worker completion using the optional notification.
4. The sender queues FINISH after writing the exact byte count and completing
   TLS shutdown. The receiver checks the exact count and absence of trailing
   bytes before it queues DONE. Publish a staged destination after successful
   completion. Discard its partial output on failure or cancellation.
5. [Cancel](reference/bulk_tcp_cancel.md) to wake pending data I/O, then
   continue stepping the control port to relay ABORT. Retire the callbacks
   and [close](reference/bulk_tcp_close.md) the endpoint. If the control
   port disconnects, cancel and close the data endpoint as well.

The configured buffer size governs each worker's application buffer. The
positive timeout in milliseconds covers connection setup and separately each
period without socket I/O progress. The complete transfer may span any number of such periods. Application
callbacks return independently. A receiver must be reachable on the dynamically allocated port.

## Run the two-process example

The [test source](tests/bulk_tcp.c) starts two processes, mounts the Styx
control connection and configures both roles. It pauses one producer while a
reverse stream and an independent scalar call complete. It also checks empty
data, key mismatch, failure after a prefix and explicit cancellation.

```sh
ctest --test-dir build -R '^styxrpc-bulk-tcp$' --output-on-failure
build/styxrpc-bulk-tcp-test --over-4gib
```

The second invocation sends and verifies 4,294,967,313 bytes in one stream
without storing a file or allocating a buffer of that size. The test exits
with status zero and prints `PASS` when every scenario succeeds.

The [bulk benchmark](examples/bulk-bench/README.md) runs configurable
volumes over one or several streams on loopback or two hosts. It records
goodput, scalar RTT during the transfer and peak RSS at both endpoints.

[Common control records](BULK_CONTROL.md) · [Local FIFO](BULK_FIFO.md)

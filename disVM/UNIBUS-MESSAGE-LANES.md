# Mounted adaptive UniBus exchange

**0.3068.** Adaptive mode also offers a dedicated lane from a fitting prefix of one tag when the encoded bytes reach half the normal message-port payload budget. The base-only profile disables this byte trigger too. [Controller reference](../lib/styxrpc/reference/message_lanes_size_trigger.md). This port is still distinct from ordinary named Channel and the IDE model reader.

[Русский](UNIBUS-MESSAGE-LANES.ru.md)

A mounted Linux DisVM guest can open `/.rpc-lanes` with `Unibus.rpcopen`.
The host opens the matching message port on the existing paired Styx session.
A native owner queues messages, drives the original port and lets the
[adaptive controller](../lib/styxrpc/MESSAGE_LANES.md) open dedicated TCP/TLS
connections as pressure rises. The guest uses the existing mixed-value
`rpcsend`, `rpcrecv` and `rpcclose` interface.

By default, scalar values and other unlisted records share ordered tag 1.
The launcher can name additional S-record tags that each have their own
order and can use independent lanes. The peer must use the same tag
mapping. Within each mapped tag the two paths preserve the same sequence.
The original `/.rpc` and player terminal keep their existing ports.

## Host configuration

Build the hosted runtime with its source-matched `DVM_TERMINAL_LAUNCH_SDK`
and `-DDVM_TERMINAL_MESSAGE_LANES=ON`. OpenSSL 1.1.1 or later is required
for the optional port. Run the existing `--styx-mount-fd` or
`--styx-mount-tcp` command with a peer that publishes `.rpc-lanes`.
The mounted guest calls `Unibus.rpcopen("/.rpc-lanes")`.

| Launcher variable | Value |
| --- | --- |
| `DVM_UNIBUS_LANES_LOCAL` | Numeric IPv4 or IPv6 bind address reachable by the peer |
| `DVM_UNIBUS_LANES_PEER` | Numeric IPv4 or IPv6 address of the peer |
| `DVM_UNIBUS_LANES_KEY_FD` | Inherited descriptor numbered at least 3. Its regular file contains exactly 32 fresh shared key bytes |
| `DVM_UNIBUS_LANES_TAGS` | Comma-separated distinct positive Uint32 S-record tags, with tag 1 implicit. Default independent tag is 65536 |
| `DVM_UNIBUS_LANES_MAX` | Positive maximum slots per direction, default 2, bounded by the configured tags and peer capacity |
| `DVM_UNIBUS_LANES_MODE` | `adaptive` by default. `base` suppresses this endpoint's offers. Use the same profile on both endpoints for a base-only run |

Provide the same fresh key through a trusted channel at both ends. An
anonymous regular descriptor such as a Linux memfd works. The process
consumes the descriptor and takes the key once. The mounted host uses
SDK side 0 and its provider uses side 1.

On this port, `rpcsend` returning 0 confirms a native queue copy. A return
of 1 asks the guest to retry the same record; -1 means rejection.
`rpcrecv` returns the next copied mixed value or nil while pending. A
full inbound mailbox delays additional intake until the guest reads it.
`rpcclose` ends the exchange and joins its native workers. Exchange
application acknowledgements before closing when delivery matters.

## Run the mounted integration test

Build the DisVM runtime with the option above and its `limbo_dis` target.
Configure the standalone StyxRPC tests with `STYXRPC_HOSTED=ON`,
`STYXRPC_BULK_TLS=ON`, `STYXRPC_MESSAGE_LANES=ON` and these two inputs.

- `STYXRPC_DISVM_LANES_RUNTIME` points to the built `disvm`.
- `STYXRPC_DISVM_LANES_LIMBO` points to the built Limbo compiler.

```sh
ctest --test-dir build-sdk -R '^styxrpc-disvm-lanes-' --output-on-failure
```

The [runner](../lib/styxrpc/tests/flashvm/disvm_message_lanes.py) compiles
the guest and runs it against an independent SDK provider. It checks bytes
and order for two application tags in both directions. The normal case
observes dedicated TCP traffic in both directions. The fallback case
provides different keys and verifies delivery through the original port.
Both cases run with the interpreter and JIT.

The [TCP benchmark](../lib/styxrpc/examples/disvm/lanes-bench/README.md)
compares both profiles on loopback or on two hosts.

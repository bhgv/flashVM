# StyxRPC diagnostics and profiling

[Русский](DIAGNOSTICS.ru.md) · [libstyxrpc](README.md) · [Paired player](../../flashVM/doc/STYX_RPC_PLAYER.md)

Use this module to measure native transport dispatch and diagnose a busy
named queue or a retained live cell. It collects counters at the StyxRPC
boundary, without changing the application wire profile. It never records
names, file contents, cell tokens or VM pointers.

## Paired programs

Run the existing FlashVM and DisVM launch commands with
`STYXRPC_DIAGNOSTICS=1` in each host's environment. With this setting,
opening the player's `.state` also captures `rpc.*` transport fields.
When the peer session closes, the player writes a
`NATIVESTYXRPC_SERVER` record and DisVM writes a `NATIVESTYXRPC_NAMED`
record to their respective standard error streams. Leave the setting
unset for ordinary launches. Each record uses whitespace-separated
`key=value` fields and can be read by the repository's
[runtime statistics tool](../../disVM/tools/runtime_stats.py).

When two FlashVMs connect in `--peer` mode, the `forward` player owns the
named registry and emits `NATIVESTYXRPC_NAMED engine=flashvm` after both of
its registry dispatchers have stopped. Use the same field names to compare
this report with the DisVM registry report.

| Fields | Meaning |
| --- | --- |
| `clients`, `reply_bytes`, `free_slots` in `.state` | Current native client count and transport reply queue state. |
| `turns`, `wait_*`, `dispatch_*`, `owner_io_*` | Owner step count and timing of the native wait, dispatch and staged I/O portions of each step. Wait time includes idle time and is separate from service time. |
| `names`, `participants`, `queued_frames`, `waiting_*` | Live named enrollments and queue occupancy at snapshot time. |
| `cells`, `cell_holds`, `carrier_tickets` | Live cell objects, leases plus transfer pins, and unconsumed carrier tickets. |
| `requests`, `rejected`, `sends`, `receives`, `abandoned` | Fully staged commands, refusals, accepted sends, frames made available to readers, and pending operations dropped by closing the fid. |
| `sent_bytes`, `received_bytes` | Complete frame payload bytes accepted or made available. |
| `send_wait_*`, `recv_wait_*` | Counts and durations of successful operations that queued inside the registry. Immediate transfers are counted as sends or receives without a wait sample. |

Each duration group consists of a sample count, total nanoseconds and maximum
nanoseconds. Timing samples are omitted when the monotonic clock is
unavailable. The counters describe each local owner, so comparing them does
not require synchronized clocks. They do not time VM instructions or give
end-to-end RPC latency. FlashVM uses its existing debugger control and
[DisVM owner diagnostics](../../disVM/runtime/DIAGNOSTIC-MAILBOX.en.md)
serve guest stack and location inspection independently.

## Independent C host

Include `<styxrpc/diagnostics.h>` and link `StyxRpc::serve`. Enable the
[server](reference/server_diagnostics_enable.md) and/or
[named registry](reference/named_diagnostics_enable.md) before they begin work.
Read [server snapshots](reference/server_diagnostics_read.md) on the owner
thread and [registry snapshots](reference/named_diagnostics_read.md)
while the registry is alive. The C API does not read the environment or
print to any stream.

## Verification

The StyxRPC test suite runs the diagnostics fixture with production DisVM
and FlashVM, then with production DisVM and a standalone C SDK peer. Each
pair exchanges and releases live named-cell leases. The fixture checks
measured native transport activity, named transfer counts and registry
drain at teardown. The debugger fixture also reads transport statistics
while stopped in AVM1. Run the configured integration tests with
`ctest -R '^styxrpc-(named-diagnostics|diagnostics-)'`.

For two FlashVMs, add `--diagnostics-only` to the
[peer test command](../../flashVM/doc/STYX_RPC_PLAYER.md#run-acceptance).
The named-channel scenario checks live reference traffic and confirms that
the forward registry drained on disconnect. Add `--tcp` to use loopback TCP.

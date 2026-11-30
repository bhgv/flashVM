# StyxRPC diagnostics and profiling

[Русский](DIAGNOSTICS.ru.md) · [libstyxrpc](README.md) · [Paired player](../../flashVM/doc/STYX_RPC_PLAYER.md)

Use this module to measure native transport dispatch and diagnose a busy
named queue or a retained live cell. It collects counters at the StyxRPC
boundary, without changing the application wire profile. Reports include module and function labels, numeric counters and outcomes.

## Paired programs

Run the existing FlashVM and DisVM launch commands with
`STYXRPC_DIAGNOSTICS=1` in each host's environment. With this setting,
opening the player’s `.state` captures `rpc.*` transport fields and a
`NATIVESTYXRPC_NAMED engine=registry` line when its peer serves the named
registry. These are live snapshots, including while AVM1 is stopped. The
transport and registry are sampled on their respective owners.

Limbo can read the same registry line using [Styxnamed.stats](../../disVM/runtime/styx-named-api/stats.md).
A connected C program uses [styxrpc_named_diagnostics_fetch](reference/named_diagnostics_fetch.md).
The query uses separate control I/O without adding a send, recv or command
sample to the registry.
When the peer session closes, the FlashVM player and the DisVM reverse
server each write a `NATIVESTYXRPC_SERVER` record to standard error.
DisVM also writes `NATIVESTYXRPC_NAMED` when its named registry retires.
Leave the setting unset for ordinary launches. Each record uses
whitespace-separated `key=value` fields.

When two FlashVMs connect in `--peer` mode, the `forward` player owns the
named registry and emits `NATIVESTYXRPC_NAMED engine=flashvm` after both of
its registry dispatchers have stopped. Use the same field names to compare
this report with the DisVM registry report.

| Fields | Meaning |
| --- | --- |
| `clients`, `reply_bytes`, `free_slots` in `.state` | Current native client count and transport reply queue state. |
| `pending_io` in `.state` | Admitted owner I/O operations still waiting for completion or retirement. |
| `turns`, `wait_*`, `dispatch_*`, `owner_io_*` | Owner step count and timing of the native wait, dispatch and staged I/O portions of each step. Wait time includes idle time and is separate from service time. |
| `names`, `participants`, `queued_frames`, `waiting_*` | Live named enrollments and queue occupancy at snapshot time. |
| `cells`, `cell_holds`, `carrier_tickets` | Live cell objects, leases plus transfer pins, and unconsumed carrier tickets. |
| `requests`, `rejected`, `sends`, `receives`, `abandoned` | Fully staged commands, refusals, accepted sends, frames made available to readers, and pending operations dropped by closing the fid. |
| `sent_bytes`, `received_bytes` | Complete frame payload bytes accepted or made available. |
| `send_wait_*`, `recv_wait_*` | Counts and durations of successful operations that queued inside the registry. Immediate transfers are counted as sends or receives without a wait sample. |

Each duration group consists of a sample count, total nanoseconds and maximum
nanoseconds. Timing samples are omitted when the monotonic clock is
unavailable. The counters describe each local owner, so comparing them does
not require synchronized clocks. Each owner times its own intervals. FlashVM uses its existing debugger control and
[DisVM owner diagnostics](../../disVM/runtime/DIAGNOSTIC-MAILBOX.en.md)
serve guest stack and location inspection independently.

## Individual calls

`STYXRPC_DIAGNOSTICS=1` also enables caller-side round-trip timing for
FlashVM and native mounted exports in DisVM. The calling process emits
one `NATIVESTYXRPC_CALL` line at completion. Its monotonic duration
includes request preparation, opening the call, execution and network
waits, and checking the reply. Subcalls get their own lines, and their
time is included in the parent’s elapsed duration.

| Field | Meaning |
| --- | --- |
| `engine` | Label of the caller: `flashvm`, `disvm`, or the C application's label. |
| `id` | Process-local sequence of completed reports. Concurrent and nested calls receive IDs in completion order. |
| `kind` | `scalar`, `managed`, `graph`, or `channel`, selected from the actual call adapter. |
| `outcome` | SDK outcome, including a peer error, an uncertain result or cancellation. DisVM reports a raised call exception as `error`. |
| `module`, `function` | Module path and export name. Spaces and other special bytes are written as `%HH`. A dash stands for an unavailable name. |
| `elapsed_ns` | Duration in nanoseconds on the caller’s clock. |

An independent C program enables the same reports before starting
client threads. [styxrpc_call_diagnostics_enable](reference/call_diagnostics_enable.md)

## VM opcode profile

Set `VM_INSTRUCTION_PROFILE=1` on DisVM or the paired FlashVM player
before launching the guest. At shutdown the VM emits one
`NATIVEVM_OPCODE` line for each nonzero count. Fields `vm`, `engine`,
`opcode` and `count` identify the guest, actual execution path, decimal
opcode and its frequency across the process. Each VM uses its own
opcode numbers. [AVM1 action codes](../../flashVM/src/avm1/action_codes.h) · [Dis instruction codes](../../disVM/upstream/include/isa.h)

| VM | What is counted |
| --- | --- |
| FlashVM | Admitted AVM1 actions in the interpreter and executed checkpoints in generated code. Artificial ends of blocks are skipped. |
| DisVM | Completed interpreter, JIT, translated and shared arithmetic steps. An instruction retried before commit contributes once when it succeeds. |

A JIT row records that the hosted JIT accepted the instruction. Its
generated code can call a runtime helper. The profile measures opcode
frequency. The RPC report measures elapsed time per call. Both switches
can be enabled in the same run.

## Guest function timing

`VM_FUNCTION_PROFILE=1` adds final `NATIVEVM_FUNCTION` rows in both VMs.
`calls`, `total_ns` and `max_ns` are the measured calls, their total and
their maximum. The interval includes nested calls and I/O waits. DisVM
uses the entry PC as `site`. For a private routine without a symbol, use
`module` and that PC. FlashVM uses a bytecode fingerprint as `site`, with
the definition name or the containing binding. Each process retains up to
2048 sites. `NATIVEVM_FUNCTION_DROPS` counts samples skipped at the limit.

## Compare captures

`NATIVESTYXRPC_REF` records use the same `STYXRPC_DIAGNOSTICS=1`
setting. Match `send` and `recv` by the `frame` fingerprint. Follow the
`related` field of a `relay` or `array` event to its upstream key.
`field_read`, `field_write`, `owner_read` and `owner_write` show the
field number and, for array operations, the index and count. The
`result` is 1 for confirmation and 0 for refusal or failure. The report
prints fingerprints and structural fields. Identical retransmissions
share a fingerprint.

Save each host's standard error to a UTF-8 file. From the repository root,
pass those files to the [runtime statistics tool](../../disVM/tools/runtime_stats.py).
Include an SDK capture when the C host emits the documented records.

```sh
python3 disVM/tools/runtime_stats.py --styxrpc flashvm.log disvm.log sdk.log
```

The `calls_by_function` summary groups RPC samples by source, module and
function and sorts by total elapsed time.

The `guest_functions` summary groups VM samples by capture, VM, module,
function and code site. It sorts by descending total time and reports the
sample count, sum, maximum and mean. The raw rows remain in `records`.

Use `reference_traces` to find each reference's events across all input
captures by key. Each event keeps its source and line number.

With no paths the tool reads standard input. It writes JSON to standard
output and keeps the source, line, report family and engine on each row,
including repeated rows. It validates known fields and duration totals.
Each duration gives samples, total, maximum and mean in nanoseconds as
decimal strings. The mean is rounded down and is `null` when there are no
samples or the count or total has saturated. An unreadable file, a capture
without any StyxRPC records, or an invalid StyxRPC record sets
`complete=false` and exits with status 1. Valid rows from the same input
are still available in the output.

## Independent C host

Include `<styxrpc/diagnostics.h>` and link `StyxRpc::serve`. Enable the
[server](reference/server_diagnostics_enable.md) and/or
[named registry](reference/named_diagnostics_enable.md) before they begin work.
Read [server snapshots](reference/server_diagnostics_read.md) on the owner
thread and [registry snapshots](reference/named_diagnostics_read.md)
while the registry is alive. The snapshot API reads state directly. To log round trips, enable the caller API separately.

## Verification

The StyxRPC test suite runs the diagnostics fixture with production DisVM
and FlashVM, then with production DisVM and a standalone C SDK peer. Each
pair exchanges and releases live named-cell leases. The fixture checks
measured native transport activity, named transfer counts and registry
drain at teardown. The debugger fixture also reads the live registry and
transport statistics while stopped in AVM1. An independent C peer queries
queue and cell counts before Limbo drains its FIFO. The callers exercise opcode reporting in both VMs and verify reentry, remote error and cancellation records. Run the configured integration tests with
`ctest -R '^styxrpc-(named-diagnostics|diagnostics-)'`.

For two FlashVMs, add `--diagnostics-only` to the
[peer test command](../../flashVM/doc/STYX_RPC_PLAYER.md#run-acceptance).
The named-channel scenario checks live reference traffic and confirms that
the forward registry drained on disconnect. Add `--tcp` to use loopback TCP.

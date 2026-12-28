# Dedicated TCP bulk benchmark

[Русский](README.ru.md) · [Transport reference](../../BULK_TCP.md)

This benchmark sends a caller-specified number of synthetic bytes over
the existing dedicated TCP/TLS profile. An independent receiver verifies
every byte from its stream ID and position. Both sides use one reusable
application buffer per stream. The workload generates data in memory and
keeps only the active buffers.

The caller divides the total evenly between independent transfers,
assigning one extra byte to each of the first streams when there is a
remainder. One stream exercises a single 64-bit length. Multiple streams
let you compare aggregate goodput for the same total. Each stream has its
own socket, worker and key at each endpoint. All offers and completions use
one UniBus message port on the Styx connection.

## Build and run locally

Install the hosted Styx and UniBus SDKs into the same prefix. Build from
the repository root on Linux with OpenSSL 1.1.1 or later and Python 3.7 or later.

```sh
cmake -S lib/styxrpc -B build-sdk -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/path/to/sdk -DSTYXRPC_HOSTED=ON \
    -DSTYXRPC_BULK_TLS=ON -DSTYXRPC_EXAMPLES=ON
cmake --build build-sdk --target styxrpc-bulk-bench

python3 lib/styxrpc/examples/bulk-bench/run.py loopback \
    --binary build-sdk/styxrpc-bulk-bench --bytes 100000000000 --lanes 1
```

The runner starts two processes, creates an anonymous key file and mounts
the control port over TCP on `127.0.0.1`. It returns JSON only after both
processes confirm the exact byte count and close their workers. For an
aggregate comparison, run `--bytes 200000000000` with `--lanes 1` and
`--lanes 4`, keeping the buffer and other settings constant.

## Run on two hosts

On both hosts set the same total and lane count. Give both processes
private copies of a regular file containing one fresh 32-byte key per
lane in lane order. Use new keys for every trial. The native process
inherits a descriptor. Open the selected control port and allow the
receiver's dynamically assigned TCP data ports from the sender.

On the receiver, bind to the measured interface and wait for `READY`.

```sh
python3 lib/styxrpc/examples/bulk-bench/run.py recv \
    --binary build-sdk/styxrpc-bulk-bench --address 192.0.2.10 --port 38082 \
    --keys /path/to/transfer.keys --bytes 200000000000 --lanes 4
```

On the sender, point to the receiver's address on that link.

```sh
python3 lib/styxrpc/examples/bulk-bench/run.py send \
    --binary build-sdk/styxrpc-bulk-bench --address 192.0.2.10 --port 38082 \
    --keys /path/to/transfer.keys --bytes 200000000000 --lanes 4
```

Keep the sender's JSON and the receiver's `RESULT recv` row. The three
numbers in that row give the verified bytes, zero in the duration field
and peak RSS in KiB. Match the byte counts before including the trial in a
comparison. Restart the receiver between trials.

## Options and measurements

| Option | Meaning |
| --- | --- |
| `--bytes` | Positive total to send, up to the transport's unsigned 64-bit range. Values use bytes, so 200 GB is 200,000,000,000 bytes. |
| `--lanes` | Number of concurrent streams, default 1. Each gets at least one byte. |
| `--buffer-bytes` | Reused application buffer per worker, default 1 MiB. The sender and receiver may choose different buffer sizes. |
| `--idle-ms` | Data-carrier inactivity timeout, default 5,000 ms. The scalar probes and the Styx mount use at most the SDK scalar wait budget. |
| `--timeout` | Python's timeout in seconds for waiting on a process, default 900. Increase it for long or slow trials. |
| `--port` | Control TCP port for `send` and `recv`. `recv` also accepts 0 to choose and announce a free port. |

Goodput divides the confirmed application bit count by the elapsed time
from the first bulk offer through the last acknowledged completion. It
includes negotiation, TLS setup and teardown, source generation and
receiver verification. Time starts after the control mount and 32 isolated
scalar probes.

During the transfer phase the sender performs an independent scalar echo
on the same Styx connection, starting at negotiation and then roughly
every 250 ms. RTT includes the complete scalar call. The JSON retains all
samples and reports nearest-rank p50 and p95 in microseconds. The Linux
peak RSS values come from `VmHWM` in `/proc/self/status` for each native
process, including its SDK and TLS buffers.

## Loopback results, 2026-12-28

Release builds on one Linux 6.18.64 x86_64 host with an AMD EPYC 9V74.
One trial is reported per row, with 1 MiB per worker and all TCP
connections on `127.0.0.1`.

| Verified volume | Streams | Elapsed, s | Goodput, Gbit/s | Isolated RTT p50 / p95, ms | Transfer RTT p50 / p95, ms | Sender / receiver VmHWM, KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 100 GB | 1 | 75.77 | 10.56 | 0.77 / 2.11 | 0.56 / 5.49 | 6,328 / 5,584 |
| 200 GB | 1 | 144.97 | 11.04 | 2.14 / 5.60 | 0.46 / 3.77 | 6,204 / 5,584 |
| 200 GB | 4 | 71.04 | 22.52 | 2.53 / 9.91 | 0.74 / 19.07 | 9,676 / 6,072 |

Four streams roughly doubled aggregate goodput for 200 GB in these trials.
The p95 scalar RTT during the transfer increased. The single-stream run
verified the entire 200,000,000,000 bytes under one transfer ID.

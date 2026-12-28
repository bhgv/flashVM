# Mounted UniBus benchmark

[Русский](README.ru.md)

The fixture compares the ordered base path and adaptive TCP/TLS for the
same `/.rpc-lanes` exchange. DisVM mounts an independent SDK provider over
TCP. In the base profile both endpoints suppress additional-lane offers.
The adaptive profile uses two independent data tags and a short probe on
the shared tag.
The probe follows the same routing policy as other records on that tag.

## Build and run

Build the hosted DisVM launcher with
[`DVM_TERMINAL_MESSAGE_LANES=ON`](../../../../../disVM/UNIBUS-MESSAGE-LANES.md)
and build its `limbo_dis` target. Install the matching hosted Styx and
UniBus SDKs into one prefix, then build the provider from the repository root.

```sh
cmake -S lib/styxrpc -B build-sdk -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/path/to/sdk \
    -DSTYXRPC_HOSTED=ON -DSTYXRPC_BULK_TLS=ON \
    -DSTYXRPC_MESSAGE_LANES=ON -DSTYXRPC_EXAMPLES=ON
cmake --build build-sdk --target styxrpc-lanes-bench-peer

python3 lib/styxrpc/examples/disvm/lanes-bench/run.py loopback \
    --runtime /path/to/disvm --limbo /path/to/limbo_dis \
    --source disVM --provider build-sdk/styxrpc-lanes-bench-peer --repeats 3
```

The runner alternates the order of the four combinations between trials.
It saves all individual RTT samples in JSON, compares independent record
and byte counters, and requires zero additional TCP batches in the base
profile. The client checks every byte of the reply and the order per tag.

## Two hosts

Use the addresses on the interface being measured. Give both hosts the
same fresh 32-byte key as a private regular file for each trial. The runner
passes an inherited descriptor. Allow the chosen base TCP port and the
ephemeral ports advertised by the adaptive listeners between the two
endpoints. Bind the provider to the address of the test interface.

On the provider host, run the following and wait for `READY`.

```sh
python3 lib/styxrpc/examples/disvm/lanes-bench/run.py serve \
    --provider build-sdk/styxrpc-lanes-bench-peer \
    --local 192.0.2.10 --peer 192.0.2.11 --port 38081 \
    --key-file /path/to/session.key --profile adaptive
```

On the DisVM host, run the matching client.

```sh
python3 lib/styxrpc/examples/disvm/lanes-bench/run.py client \
    --runtime /path/to/disvm --limbo /path/to/limbo_dis --source disVM \
    --local 192.0.2.11 --peer 192.0.2.10 --port 38081 \
    --key-file /path/to/session.key --profile adaptive --mode jit
```

Keep the client JSON and the corresponding `PEER` row. Its six numbers
give the data records, one-way application bytes, probes including warmup,
TCP batch finishes from DisVM, TCP batch acknowledgements from DisVM for
provider uploads, and aborts observed by the provider. Restart the provider
for every trial. Alternate `base` and `adaptive` on both hosts and run
each with `interpreter` and `jit`.

## Measurement

- Each trial sends 2,048 data records of 384 bytes, for 786,432 application
  bytes per direction. Each of the 64 windows sends 16 records per tag.
- Four initial probes serve as warmup. The isolated RTT sample contains
  32 probes. The loaded sample contains one probe inserted halfway through
  each window. Both use a 16-byte application payload. The guest measures
  elapsed time using its monotonic millisecond clock.
- Goodput divides the total echoed application bytes in both directions
  by the full window phase. It includes guest scheduling, transport setup
  during the window, and reply verification. It excludes mount, warmup,
  isolated RTT probes and teardown. Framing and probe bytes do not enter
  the goodput numerator. The summary uses median trial goodput and pooled
  nearest-rank p50 and p95 RTT.
- This fixture measures message exchange. To measure a 100–200 GB payload,
  use the [separate bulk-stream profile](../../../BULK_TCP.md).

## Loopback results, 2026-12-28

Two processes on a Linux 6.18.64 x86_64 host with an AMD EPYC 9V74, using
Release builds and three trials per combination. The TCP mount and the
additional TCP/TLS sockets all used `127.0.0.1`.

| DisVM mode | Profile | Median echo goodput, KiB/s | Isolated RTT p50 / p95, ms | Loaded RTT p50 / p95, ms | Completed TCP batches from / to DisVM |
| --- | --- | ---: | ---: | ---: | ---: |
| Interpreter | Base | 45.1 | 6 / 13 | 161 / 376 | 0 / 0 |
| Interpreter | Adaptive | 40.5 | 5 / 8 | 10 / 90 | 382 / 385 |
| JIT | Base | 44.1 | 7 / 21 | 145 / 297 | 0 / 0 |
| JIT | Adaptive | 38.3 | 5 / 11 | 11 / 131 | 384 / 392 |

All trials verified 786,432 application bytes per direction. The provider
observed no aborts. For these short bursts, adaptive scheduling cut the
loaded p95 by 4.2× in the interpreter and 2.3× in JIT. Median echo goodput
was 10% lower in the interpreter and 13% lower in JIT. Cross-host goodput
and latency are pending.

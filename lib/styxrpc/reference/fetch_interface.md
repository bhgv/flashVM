# styxrpc-fetch-interface

[Русский](fetch_interface.ru.md) · [Source](../src/fetch_interface.c#L199) · [Format](../DIS_INTERFACE.md) · [Example](../examples/disvm/embedded-interface/README.md)

```sh
styxrpc-fetch-interface (--tcp HOST PORT | --listen HOST PORT | --fd FD) \
  [--reverse] [--binary] (--file PATH | --module DIR | --live IMAGE)
```

Build with `STYXRPC_HOSTED=ON` or `STYXRPC_EXAMPLES=ON`. The program uses an explicitly granted P9MX Styx connection with two lanes. The command mounts one lane and serves the empty reverse namespace on the other for the duration of the fetch.

| Option | Meaning |
| --- | --- |
| `--tcp HOST PORT` | Connect to the authorized provider. Use a decimal port from 1 through 65535. |
| `--listen HOST PORT` | Accept one connection on the explicit address, normally from a DisVM mounting the inspector. Port 0 reserves an available port and prints it on standard error. |
| `--fd FD` | Adopt an inherited connected stream with descriptor number at least 3. |
| `--reverse` | Read lane 1. This is the default for `--listen`. Dialed and inherited streams default to lane 0. |
| `--file PATH` | Read an opened image or a raw `.module-info` file from the peer's VFS. This does not request a module load. |
| `--module DIR` | Read the checked `.module-info` child of an already published module directory. E.g. `mounted/catalogue.dis`. |
| `--live IMAGE` | Ask DisVM to retain a generation of the relative path under its live loader. This requires `--live-dis-load` on the mounted DisVM. The request and directory remain open through the read. |
| `--binary` | Write the exact validated `DIM1` block. Without this flag, write the readable Limbo declaration with its original formatting. |

Write the result to standard output. Success returns 0, an invalid command line returns 2, and refused, absent, malformed or unwritable output returns 1. The command waits for the connection and request on the calling process. The TCP connection and individual Styx I/O use 5000 ms budgets, and the live startup check polls for up to 2000 ms after attach, subject to I/O time. `--listen` waits for one accepting connection. Closing the connection retires its fids. This command does not parse the downloaded source as a language or call any exported method.

## Example

In the inspector's working directory, run:

```sh
styxrpc-fetch-interface --listen 127.0.0.1 7447 --binary --live catalogue.dis > catalogue.module-info
```

In the DisVM provider's working directory, containing `catalogue.dis` and an application that stays active for the request, run:

```sh
disvm --styx-mount-tcp 127.0.0.1 7447 --at /peer --live-dis-load -- --native-spawn --no-jit owner.dis
```

Treat the result as valid after an exit status of 0. Use `include "catalogue.module-info";` in a Limbo client. For a listing instead, omit `--binary` and redirect to `catalogue.m` or leave standard output on the terminal. To read a FlashVM publication from a mounted DisVM session, use the same `.module-info` file through [Styxmodule.readinfo](https://github.com/bhgv/flashVM/blob/master/disVM/module/STYXMODULE-READINFO.md). This also works while the paired player is serving the SWF on that connection.

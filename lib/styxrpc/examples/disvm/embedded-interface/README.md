# Bind a Dis module using only its compiled public interface

[Русский](README.ru.md) · [SDK examples](../../README.md) · [Format and C reference](../../../DIS_INTERFACE.md)

This example uses one Limbo caller for three providers. It first loads the original Dis implementation from a local directory. It then loads a C implementation through a mounted libstyxrpc tree. Finally it requests a live instance from another DisVM and links by the returned generation path. All three runs print the same marker. During client compilation the target's only interface input is `catalogue.dis`.

## Build and run

The compiler uses a writable temporary directory for binary includes. Set `TMPDIR` when the workspace has no writable `/tmp`.

Requirements are a current native DisVM and its hosted 64-bit Limbo bootstrap, Python 3, and independently installed `Styx` and `Unibus` packages for the C SDK. In the checkout root, with those tools already built, put their paths into the following commands. [Native runtime build](https://github.com/bhgv/flashVM/blob/master/disVM/runtime/README.md) · [SDK build](../../../README.md#build)

```sh
cmake -S lib/styxrpc -B build/rpc \
    -DCMAKE_PREFIX_PATH=/path/to/prefix \
    -DSTYXRPC_EXAMPLES=ON \
    -DSTYXRPC_DISVM_SOURCE="$PWD/disVM" \
    -DSTYXRPC_DISVM_BUILD="$PWD/build/disvm"
cmake --build build/rpc --target styxrpc-embedded-interface-device
cmake --build build/rpc --target styxrpc-fetch-interface
ctest --test-dir build/rpc -R styxrpc-disvm-embedded-interface --output-on-failure
```

The four tests cover the interpreter and JIT, each over a local Unix stream and loopback TCP. Each runs the three bindings and recompiles against a fetched interface. With `ctest -V`, expect lines with `PASS embedded declaration and typed Dis load` per test. The driver [dis_interface.py](../../../tests/flashvm/dis_interface.py) builds into separate temporary owner and caller directories. It deletes the owner's source interface after building the image, copies only the compiled target interface to the caller, and deletes that copy after the local run. The mounted runs then depend on their provider. The two DisVM mounts in the live variant use a test relay to pair their two existing Styx streams. The relay leaves the 9P messages unchanged.

## Follow the code

| Source | Role |
| --- | --- |
| [`catalogue.m`](catalogue.m#L4) | Declares `Step = 42`, `Label`, the signed `big` boundary `Floor`, the `Entry` ADT with `Entry.Initial`, the `Item` alias and `add`. |
| [`catalogue.b`](catalogue.b#L11) | Implements `add(input)` by adding the exact `Step` constant. |
| [`client.b`](client.b#L8) | Includes the compiled declaration, gets metadata from a local anchor, a mounted directory or an exact live generation, and checks names and values before the typed call. It releases the typed module and its live request in that order and reads the saved description after closure. |
| [`device.c`](device.c) | Publishes the C `add` callback under a matching compiled signature. It copies the description out of `catalogue.dis`, serves positioned reads on `.module-info`, and destroys the server before destroying the module. |
| [`owner.b`](owner.b#L12) | Keeps the native live service active until the driver signals completion. |

The short expression `answer := catalogue->add(Catalogue->Step);` returns `84` on either implementation. The Limbo client also constructs an `Entry` via the compiled alias `Catalogue->Item`. An absent declaration, a mismatched typed link or a failed call raises before the success marker. The C provider validates the constant metadata before starting and refuses Int32 overflow in its callback. Temporary directories, owner processes and the connected streams are released when the driver finishes.

[Limbo loading and reflection reference](https://github.com/bhgv/flashVM/blob/master/disVM/COMPILED-INTERFACES.md) · [AS2 example](../LIVE_STAGE.md#named-adt-calls) · [C provider API](../../../reference/module_set_info.md)

## Fetch and recompile

The driver reads the live DisVM with [`styxrpc-fetch-interface`](../../../reference/fetch_interface.md) and checks the printable declaration from the C provider. A client built from `native.module-info` links a fresh DisVM instance. When the FlashVM player and AS2/FIR/SWL tools are configured, [the SWF publishes the description](flash-publish.as) and [an increment method](flash-increment.as). [The Limbo client](flash-reader.b) finds `Step`, binds `Catalogue` at its mounted path, obtains 84 and saves `flash.module-info`. On the next run a separate client builds from that file and invokes the same AS implementation. With `ctest -V`, the paired variant also prints `PASS FlashVM exported public interface and typed Dis load`.

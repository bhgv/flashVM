# SWF 9 interface calls over StyxRPC

**Important:** SWF outputs are not tracked in Git. Use the source build recipe and output directory; see [source-only](../../../../../../docs/SOURCE-ONLY.md).

[Русский](README.ru.md) · [AVM2 interfaces](../../../../../../flashVM/doc/AVM2_INHERITANCE.md#interfaces)

[CellMovie.as](bridge/CellMovie.as) opens `/avm2-cells` and exchanges live
`Ref` values with the [Limbo peer](../../avm2_cells.b). The peer changes the
FlashVM cell from 4 to 41. The movie calls [ICellChange](bridge/ICellChange.as)
to raise it to 42. The movie casts, throws and catches an incoming Limbo
`Ref` as a typed value. It requests a second live cell from Limbo and passes that lease to
[CellDelta](bridge/CellDelta.as). The typed catch stores the original
`Ref` in an Object property and an Array element and compares their
identity. `Function.apply` passes the list to a bound method. Addition
calls `CellDelta.valueOf`, which reads and sums the fields of the live
Limbo record. The bound method checks the original `Ref` and callee in
its `arguments` array.
[CellChange](bridge/CellChange.as) writes 57 through
the lease, then the movie runs `finally`, checks identity and returns the
same lease. The peer checks the revision conflict and reads the returned
lease after channel close.

<a id="generated-cells"></a>
## Generated movies and the Limbo owner

Use the FlashVM test build with the StyxRPC bridge and build `flashvm_tests_avm2_worker_values` alongside `flashvm_styx_player`. Enable the [paired SDK tests](../../../../examples/disvm/REF_PORT_CANCELLATION.md) and pass the absolute path of the first executable as `STYXRPC_FLASHVM_CELL_GENERATOR` and the second as `STYXRPC_FLASHVM_PLAYER`. The generator is optional. When selected, both executables must exist. In the configured SDK build directory run

```sh
ctest -R '^styxrpc-avm2-cell' --output-on-failure
```

[The generator check](../../cell_generator.py) compares the ABC payload and header for SWF9 through SWF43 and verifies that rejected versions leave the destination untouched. The test binary accepts `--paired-swf OUTPUT [VERSION]`. The decimal version defaults to 9. It rejects leading zeros, signs and values outside 9–43. It replaces OUTPUT on success. Use a disposable file.

Twelve [paired tests](../../avm2_cells.py) run SWF9, SWF37 and SWF43 with the interpreter and JIT over Unix sockets and loopback TCP. The AVM2 movie shares an initial 4 with [Limbo](../../avm2_cells.b), which writes 41. The movie writes 42. A commit using the stale revision must fail. Limbo then publishes a 7 and checks 57 through both aliases, including after closing the port. In the Python driver, `--generator PATH --swf-version N` selects a particular version and checks its FWS header before launch. The other input modes use externally authored movies. Flex interface coverage is reported separately.

## Build and run

Run `./build-static-cell.sh OUTPUT_DIR --swc` to build the same
live-cell exchange as an importable library. [startCells](bridge/startCells.as)
starts the class from a native entry. The [SWC project test](../../../../../../flashVM/tests/fixtures/avm2/README.md#flex-library-with-a-native-as3-project)
links it into `Cells.swf`. The native entry also publishes an `int` local
through `ref`, passes its `Ref` to a source `asinc` block and returns the
resulting lease to DisVM. DisVM writes through both leases and checks the
value after closing the first one. [Native AS3 entry](../../../../../../flashVM/tests/fixtures/avm2/project/swc/NativeCells.as3)

Configure the same SDK build with `-DSTYXRPC_FLASHVM_SOURCE_ASINC_MOVIE=/path/to/Cells.swf`.
Run `ctest --output-on-failure -R '^styxrpc-avm2-source-asinc-'` for the
interpreter and JIT over Unix sockets and TCP. `avm2_cells.py` accepts the
movie directly through `--interface-movie` and checks the lexical-cell trace
when given `--source-asinc`. [Pair test](../../avm2_cells.py)

Use Apache Flex 4.16.1 in `FLEX_HOME` and the Flash Player 9
`playerglobal.swc` in `$PLAYERGLOBAL_HOME/9.0`. Run from this directory.
[Channel](stubs/flashvm/Channel.as) and [Ref](stubs/flashvm/Ref.as) supply
compile-time signatures. External linkage leaves their implementation to
the FlashVM runtime.

```sh
"$FLEX_HOME/bin/compc" -compiler.source-path=stubs -target-player=9.0.0 \
  -swf-version=9 -include-classes flashvm.Channel flashvm.Ref -output=flashvm-types.swc
"$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.external-library-path+=flashvm-types.swc \
  -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.omit-trace-statements=false \
  -compiler.compress=false -static-link-runtime-shared-libraries=true -output=CellMovie.swf bridge/CellMovie.as
```

Run `ctest -R styxrpc-avm2-interfaces --output-on-failure` in a libstyxrpc
build configured with `STYXRPC_DISVM_SOURCE`, `STYXRPC_DISVM_BUILD` and
`STYXRPC_FLASHVM_PLAYER`. The four tests use interpreter and JIT modes with
a local socket pair and with TCP. The harness requires both the movie
and the Limbo peer to finish the exchange.
[Test harness](../../avm2_cells.py) ·
[StyxRPC integration checklist](../../../../README.md)

## Static callback fixture

[FixedCellOwner](bridge/FixedCellOwner.as) holds the initial FlashVM cell
in a public wildcard field. The Limbo write is visible through that
property. The AS3 interface then writes 42 through its Ref before sending
the same lease back to Limbo.

[StaticCellMovie.as](bridge/StaticCellMovie.as) stores its named `Channel`
in [StaticCellRelay](bridge/StaticCellRelay.as). It passes the incoming `Ref`
as a retained [setTimeout argument](../../../../../../flashVM/doc/AVM2_BITMAP_TIMER.md#timer-and-deferred-callbacks).
The timeout stores the first lease in the class and in [bridgeLease](bridge/bridgeLease.as).
It requests a second Limbo lease, creates two local cells and starts
`StaticCellRelay.updateCell` through [Async.run](stubs/flashvm/Async.as) with 15
arguments. The worker verifies distinct live cells, aliases, a cycle, ordinary
values and the rest array. It checks `"value" in ref` on all four live cells
before reading their values. The test checks native methods and fields on
Channel, Async, Task, TaskResult, Table and its iterator. It resolves the `Ref`
class by qualified name and checks the reflected names of imported references
and the copied Table inside the worker. A copied `ColorTransform` retains its alias
in the transferred graph, and the worker edits its copy. A copied Table shares
the graph. The worker opens
a bound iterator, updates an existing entry and adds a key. It checks numeric
and string key presence independently, including an entry containing undefined,
then deletes those entries. The cursor reads updated values and skips removed
keys. The worker writes all four cells and returns the graph. The owner checks
the copied Table, writes through both returned local leases and sends both
Limbo leases back.
The final reply runs through `Async.post`.

The reply method stores the lease under a computed key, reads through the
computed Ref member and sends the same lease from a typed RangeError handler.
It then deletes the dynamic property. Compile the fixture using the Flex
settings above.

```sh
./build-static-cell.sh /tmp/flashvm-statics
```

Pass the resulting `StaticCellMovie.swf` to the [paired harness](../../avm2_cells.py)
as `--interface-movie`. Run with and without `--jit` and `--tcp` to
exercise both execution engines and transports.

Use `--cancel` with the current static fixture. After the mixed argument
and result checks, a worker waits on its own channel enrollment. The owner
cancels it and receives the peer's next value. The owner then closes its
enrollment with `wire["delete"]()` and opens the same service in the same
session with an extracted `Channel.open`. It returns both original leases
through the new enrollment. The fixture also calls extracted `send`, `recv`,
`Async.run` and `Task.onDone` functions.

Add `--typed-cells` with `--interface-movie` to require the typed Styx
lease trace. The movie publishes a `uint` static field. Limbo rejects a
fractional write without changing the value and writes 4,294,967,295.
The owner's next write applies AS3 coercion and both leases see 4,294,967,294.
The [authored cell exchange](bridge/AuthoredCellExchange.as) also runs under
this flag. Limbo reads two complete graphs, checks an indexed field and a
cycle, and uses the revision to replace the current graph with the previous
one. The owner restores the exact class and checks a worker replacement on
both leases. Limbo then checks eviction of the older graph.
The fixture includes 24 KiB of counted text in one class slot. Each process
proposes a new graph at the other process's cell and the creator commits
after validation. A stale offer loses to a concurrent update. The same
connection then completes the ordinary Ref and timer handshake.

Set `STYXRPC_FLASHVM_STATIC_CELL_MOVIE` to the built movie when configuring
the [SDK integration tests](../../../../cmake/DisvmTests.cmake) with
`STYXRPC_FLASHVM_PLAYER`. CTest registers the class-cell case for Unix and
TCP in each engine.

Add `--worker-classes` to require the class alias and owner isolation checks.
The worker reads `ColorTransform` from a static `Class` slot and `Ref` from
[a package slot](bridge/bridgeClass.as). It checks class identity, constructs
objects through the aliases and replaces its own aliases. The owner checks
its values and verifies that a worker reading an owner display object
returns the unsupported status. A local worker then replaces an authored
class value through a live cell and returns the lease while the Styx session
is active. The same checks work on the movie linked from `StaticCell.swc`.

Run with `--worker-arrays` to check copied Object and Array subclasses and Class tokens.
[WorkerRecord](bridge/WorkerRecord.as) keeps its private typed field, methods,
repeated references and a cycle through the enclosing argument array. The owner
checks the worker's updated field, its own original value and the constructor count.
The same graph contains a static method and a bound instance method. The latter
appears in the argument, on its own receiver, and in an implicit static slot.
The task and the owner call the restored methods and check the receiver cycle.
The fixture then launches each bound method directly. The worker checks that
the explicit receiver argument is identical to `this`. The two returned copies
contain the updated field and element while the original receivers keep their values.
The worker creates [LazyWorkerArray](bridge/LazyWorkerArray.as) before the
class has been initialized by the owner. Its return restores a declared
field, indexed aliases and a cycle. The owner's class initializer polls
the task and observes a pending result. The constructor count stays zero
on the owner. The next worker returns the [lazy authored class](bridge/WorkerResultType.as)
directly and then a separate worker returns the built-in `Array` token. Both resolve to the
owner's class identity. The lazy initializer still sees a pending task. The
argument graph and the returned graph both carry repeated built-in and
authored Class tokens. A [lazy class nested in a cyclic result](bridge/WorkerGraphResultType.as)
resolves once in the launch domain. The test checks class identity, the
cycle, and pending status during initialization.
Another worker receives the same authored Class as an explicit argument,
an activation capture and an array element captured with it. All three
references resolve to one token in the worker heap.

## Text cell fixture

[TextCellMovie.as](bridge/TextCellMovie.as) reads a Limbo-owned string through
a live Ref and obtains a `Date` timestamp from the numeric cell. It serializes
a cyclic object containing both values as AMF3 and compresses it with zlib.
After decoding it checks the cycle and the identity of the repeated date.
It draws a vector shape and places a linear gradient with a `Matrix`, both
using the restored width. It transfers the shape from a temporary
`Sprite` to index zero in the movie. The measured width contributes to the reply for
the numeric cell. The movie then splits
the text with a RegExp and finds a UTF-16 boundary with
`scalarOffset`. A String replacement callback formats the updated text
before the write to Limbo. Math computes the numeric result.
An AS3 comparator reads the live cells during sorting. The fixture checks
the index permutation and sorts the retained leases in place.
Array search checks that both sorted references are the original values. Callbacks
passed to `map` and `forEach` update the values through those references and
send the original leases back to DisVM in order.
For the movie compilation above, use `bridge/TextCellMovie.as` as the source
and `TextCellMovie.swf` as the output. Pass the file to the
[paired harness](../../avm2_cells.py) with `--text-movie`.

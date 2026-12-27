# SWF 9 document class and domain fixtures

**Important:** SWF outputs are not tracked in Git. Use the source build recipe and output directory; see [source-only](../../../../docs/SOURCE-ONLY.md).

[Русский](README.ru.md) · [ABC playback profile](../../../doc/SWF_DOCUMENT_METADATA.md#abc-container)

## Flex library with a native AS3 project

With the Player 9 SDK configured as below, run
`./build-swc-project.sh OUTPUT_DIR` from this directory. The script compiles
[unitPrice](project/swc/measures/unitPrice.as), its separate static
[class](project/swc/measures/ForeignRate.as) and
[deliveryFee](project/swc/measures/deliveryFee.as) into a code SWC.
[SwcQuote](project/swc/SwcQuote.as3) calls the static class method first,
then exercises library functions with explicit, defaulted and rest arguments.

The [Dis test runner](../../../../disVM/runtime/test_as3_project.py)
takes the runtime, this directory's `project` folder, the engine switch,
an unused output directory and the generated `StatefulLibrary.swc`.
It checks the sibling archive and an explicit snapshot, confirms that
bad imports produce diagnostics and exports the SWF 9 movies and debug index.
The [playback test](../../avm2_native_document.cpp) checks `Library.swf`,
`Library-debug.swf` and `Library-labeled.swf` in both engines. The
[source debugger](../../avm2_source_debug.cpp) accepts `--swc` with the debug
movie and index. These checks cover named scenes, pixels after collection,
the Flex class initializer and the step into `ForeignRate.rate`.
Use `--static` with `Defaults-debug.swf` and `Defaults-debug.sources`
to stop at the class-qualified call site and step into the authored
static method [Payload.amplify](project/Payload.as3).

An optional final argument supplies `StaticCell.swc` built for the
[paired live-cell test](../../../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md).
The runner compiles [NativeCells](project/swc/NativeCells.as3) into `Cells.swf`
for the same socket/TCP exchange test. Generated images stay in the output directory.

## Native inheritance and embedded Flex art

`./build-swc-art.sh OUTPUT_DIR` builds `Tile.swc` with the same Flex and
Player 9 setup. A [source generator](make_swc_art.py) emits the two-frame
sprite with bitmap fills, a glyph and two morphs. [Panel](project/swc-art/art/Panel.as)
embeds it with Flex. The same script builds `RuleScore.swc` for the
constructor and interface film. An intermediate `Interfaces.swc` supplies
types to Flex. The native project compiles the interface sources.
Add `--combined` to build `CombinedArt.swc` with both the sprite and scoring
scripts. Use it as the art argument in the inheritance runner to check that
the linker drops the unused scoring script and keeps the embedded sprite.
The [native project](../../../../ide/dis/examples/as3-inheritance/README.md)
links that archive beside the code SWC and an authored timeline with
overlapping IDs. It checks virtual dispatch, inherited fields and frame
methods, relocated pixels, a source breakpoint in the override and a
call to StyxRPC through an inherited method.

## Document class and domain fixtures

Apache Flex 4.16.1 built these original SWF 9 files. [Main.as](demo/Main.as)
prints from the static initializer, then writes the native root's `x` and
reads the first frame and its coordinate from the constructor. [Fails.as](demo/Fails.as)
starts a `Sprite` document and terminates with an uncaught exception.
[The playback test](../../avm2_document_class.cpp) checks initialization order,
root identity, one attempt per load, frame loops, reload and failed resolution.
It selects the interpreter and JIT, and checks their actual entry counts.

[DomainMain.as](demo/DomainMain.as) reads and increments the package variable
in [counter.as](demo/counter.as). With default optimization Flex emits both
scripts in one lazy `DoABC`. The other build emits two `DoABC` tags. Both
movies print `domain value 18`. The [domain test](../../avm2_movie_domains.cpp)
loads both original files as roots and as nested movies with independent
state. The [Styx VFS test](../../styxrpc/avm2-movies.c) runs AVM1 load requests
for those bytes in a memory filesystem and checks error recovery and unload.

[SymbolMovie.as](demo/SymbolMovie.as) instantiates [Badge.as](demo/Badge.as)
and calls a method on a badge placed on the timeline. Flex emits the class
scripts in one `DoABC` with default optimization and in two with optimization
disabled. The [linked-symbol test](../../avm2_linked_symbols.cpp) adds a
two-frame library sprite and timeline placements in memory. It checks that
the placements have independent fields, that `new Badge()` uses the same
library frames, and that an instance field keeps a removed child alive.

Use the Apache Flex SDK with the Flash Player 9 `playerglobal.swc` available at
`$PLAYERGLOBAL_HOME/9.0/playerglobal.swc`. Run from this directory. The explicit
trace option keeps the observables in the output, and `-compiler.compress=false`
makes Main an FWS file. Fails uses the compiler's ordinary CWS output.

```sh
export PLAYERGLOBAL_HOME="/path/to/sdk/frameworks/libs/player"
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=Main.swf demo/Main.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false \
  -static-link-runtime-shared-libraries=true -output=Fails.swf demo/Fails.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainMain.swf demo/DomainMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainSeparate.swf demo/DomainMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=SymbolMovie.swf demo/SymbolMovie.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=SymbolMovieSeparate.swf demo/SymbolMovie.as
```

Compiler date fields can differ on regeneration. The test uses both actual
files and derives two FWS failure and timeline cases from Main in memory.
Build `flashvm_tests_avm2_document_class` with `FVM_BUILD_TESTS=ON`, then
run `ctest -R avm2_document_class --output-on-failure` in the build directory.
The successful document emits `class initialized` then `document ready 1 7`.
The other emits `constructor started` and throws `constructor failed`.
Build `flashvm_tests_avm2_movie_domains` and run
`ctest -R avm2_movie_domains --output-on-failure` to check domain resolution. On a Unix host with the Styx
SDK enabled, build `flashvm_tests_styxrpc_avm2_movies` and run
`ctest -R styxrpc_avm2_movies --output-on-failure` for VFS playback.
Build `flashvm_tests_avm2_linked_symbols` and run
`ctest -R avm2_linked_symbols --output-on-failure` to check class-bound sprites.
The first frame includes `placed 15 5` and `badge 0 2 4 3`. The second frame
constructs the replacement and prints `badge 30 2 4 3`.

## Build Loader fixtures

[LoadMain.as](demo/LoadMain.as) drives `LoaderInfo` events through requests to
the memory mount. [LoadChild.as](demo/LoadChild.as) opens a path relative to
its own SWF and records completion. Both original SWF 9 files come from the
same Flex SDK. Use the `PLAYERGLOBAL_HOME` setting above.

```sh
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=LoadMain.swf demo/LoadMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=LoadChild.swf demo/LoadChild.as
```

Run `ctest -R avm2_loader --output-on-failure` after building
`flashvm_tests_avm2_loader`. The retained `LoadChild.swf` resolves a leaf
relative to `/project/sub` and prints `nested ready /project/sub/leaf.swf`.
The replacement cases check `init 17 /project/sub/child.swf 1`, pending
leaf cancellation in `COMPLETE`, `former 17 null` and recovery after a
malformed or missing input. `Main.swf` supplies the leaf and the recovery
image. The Unix Styx test uses the same documents in an attached session.
[Loader usage and event contracts](../../../doc/AVM2_SWF_LOADER.md)

## Build inheritance fixtures

[InheritedMovie.as](demo/InheritedMovie.as) extends [TunedGauge.as](demo/TunedGauge.as)
and [BaseGauge.as](demo/BaseGauge.as) along the document's MovieClip chain. It
also creates the ordinary [Counter.as](demo/Counter.as) and [ScaledCounter.as](demo/ScaledCounter.as)
objects. Flex emits one `DoABC` with default optimization and five with
optimization disabled. Use the same `PLAYERGLOBAL_HOME` setting above.

```sh
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=InheritedMovie.swf demo/InheritedMovie.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=InheritedSeparate.swf demo/InheritedMovie.as
```

Build `flashvm_tests_avm2_inheritance` and run
`ctest -R avm2_inheritance --output-on-failure`. The test adds a two-frame
`SymbolClass` placement and derives four rejected inputs from the optimized
film in memory. The two compiler outputs stay available as built.
[Inheritance and accessors](../../../doc/AVM2_INHERITANCE.md)

## Build interface fixtures

[InterfaceMovie.as](demo/InterfaceMovie.as) tests an [IValue](demo/IValue.as)
inherited through two paths from [IMeter](demo/IMeter.as) and
[ICalibration](demo/ICalibration.as). [BaseMeter](demo/BaseMeter.as) provides
the required getter, setter and method. [ScaledMeter](demo/ScaledMeter.as)
overrides the method and retains the interface contracts. Use the Flex SDK
in `FLEX_HOME` and the Flash Player 9 `PLAYERGLOBAL_HOME` above.
Run from this directory. The two compiler outputs use one and six `DoABC`
blocks.

```sh
for optimization in true false; do
  output=InterfaceMovie.swf
  if [ "$optimization" = false ]; then output=InterfaceSeparate.swf; fi
  "$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.optimize="$optimization" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false \
    -compiler.omit-trace-statements=false -compiler.compress=false \
    -static-link-runtime-shared-libraries=true -output="$output" demo/InterfaceMovie.as
done
```

Run `ctest -R avm2_interfaces --output-on-failure` after building
`flashvm_tests_avm2_interfaces`. Both movies print
`interface 46 28 true true true false true true`. The numbers come from
the overridden method, getter and extracted method. The Booleans record
interface membership, the unrelated class and failed and null casts.
[Playback test](../../avm2_interfaces.cpp) ·
[Interface lookup](../../../doc/AVM2_INHERITANCE.md#interfaces)

## Build exception fixtures

[ExceptionsMovie.as](demo/ExceptionsMovie.as) throws typed and wildcard
values through calls, exercises `switch`, leaves a loop through `finally`,
and preserves an uncaught string after cleanup. The trace sink injects a
native resource fault so the movie can read its diagnostic context from
`catch (problem:Error)`. Use the same Flex and playerglobal setup as above.

```sh
for optimization in true false; do
  output=ExceptionsMovie.swf
  if [ "$optimization" = false ]; then output=ExceptionsSeparate.swf; fi
  "$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.optimize="$optimization" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false \
    -compiler.omit-trace-statements=false -compiler.compress=false \
    -static-link-runtime-shared-libraries=true -output="$output" demo/ExceptionsMovie.as
done
```

Build `flashvm_tests_avm2_exceptions` and run
`ctest -V -R avm2_exceptions`. The two films must produce the same trace in
the interpreter and machine code. A separate set of in-memory ABC programs
checks backwards dispatch and rejects malformed switch and catch records.
[Playback and verifier test](../../avm2_exceptions.cpp)

## Build static member tests

[StaticsMovie.as](demo/StaticsMovie.as) exercises static state, accessors,
a method value and a failed initializer with the Flash Player 9 API.
[StaticState.as](demo/StaticState.as) initializes fields and creates its
own instance. [DerivedStatics.as](demo/derived/DerivedStatics.as) resolves
protected state from a different package.
Use `FLEX_HOME` and `PLAYERGLOBAL_HOME` as above, then run from this directory.

```sh
./build-statics.sh /tmp/flashvm-statics
```

Pass the generated `Statics-*.swf` files to `flashvm_tests_avm2_statics`
to check both Flex layouts. Running the test without files assembles the
numeric slot fixture and rejection cases in memory.
[Playback test](../../avm2_statics.cpp)

## Build dynamic property tests

[DynamicMovie.as](demo/DynamicMovie.as) exercises per-instance storage, public
keys containing NUL, fixed accessors, sealed-instance errors and typed
`EOFError` handlers. The root also combines a native display property with a
dynamic property. The test checks the trace and actual native entries.

```sh
./build-dynamic.sh /tmp/flashvm-dynamic
```

Pass both generated movies to [flashvm_tests_avm2_dynamic](../../avm2_dynamic.cpp).
Running it without arguments verifies `in` and computed deletion in synthetic
ABC and checks rejection of an insufficient operand stack.


## Build enumeration and Array tests

[EnumerationMovie.as](demo/EnumerationMovie.as) covers `for in` and nested
`for each` cursors, deletion during iteration, a dynamic class with a fixed
field, a prototype and a public name containing NUL. The movie also uses Array
construction, sparse indices, an indirect class call, AS3-qualified methods and
a caught invalid length. Keys in the AVM2 snapshot are counted strings.
The profile verifies ordinary compiled loop indices within their activation.

```sh
./build-enumeration.sh /tmp/flashvm-enumeration
```

Pass both generated movies to [flashvm_tests_avm2_enumeration](../../avm2_enumeration.cpp).
With no arguments the test assembles SWF 9 in memory and rejects invalid register
operands and stack underflow.

## Build variadic call tests

[VariadicMovie.as](demo/VariadicMovie.as) covers rest arrays, optional
parameters, bound Function methods, sparse argument lists, typed errors
and a variadic superclass constructor. Generate both variants with Flash
Player 9's `playerglobal.swc` available to the Flex SDK.

```sh
./build-variadic.sh /tmp/flashvm-variadic
```

Pass both movies to [flashvm_tests_avm2_variadic](../../avm2_variadic.cpp).
The test builds its own ABC for `callstatic`, explicit closure receivers
and invalid frames. It compares traces and checks native entry counts.

## Build arguments and type tests

[ArgumentsMovie.as](demo/ArgumentsMovie.as) covers the actual argument
array, bound callee recursion, Flex closure scopes, `typeof`, late type tests
and scalar conversion. Flex uses Flash Player 9's `playerglobal.swc`.

```sh
./build-arguments.sh /tmp/flashvm-arguments
```

Pass both movies to [flashvm_tests_avm2_arguments](../../avm2_arguments.cpp).
The test builds ABC in memory to check closure identity and verifier errors
for conflicting flags and a missing arguments register.

## Build object conversion tests

[PrimitiveMovie.as](demo/PrimitiveMovie.as) compares the callback order
for arithmetic, ordering and string conversion. It exercises `Object`
construction and catches errors thrown during conversion. Flex uses the
Flash Player 9 `playerglobal.swc`.

```sh
./build-primitives.sh /tmp/flashvm-primitives
```

Pass both movies to [flashvm_tests_avm2_primitives](../../avm2_primitives.cpp).
It assembles ABC to exercise `convert_o` on a scalar, null and undefined
and checks that both engines actually enter their selected execution path.

## Build text and Math tests

[TextNumericMovie.as](demo/TextNumericMovie.as) tests UTF-16 indices, embedded
zeroes, methods selected by computed names, extracted Functions, Math
coercions and numeric constants.
Use the Flash Player 9 `playerglobal.swc` with the Flex SDK.

```sh
./build-text-numeric.sh /tmp/flashvm-text
```

Pass both movies to [flashvm_tests_avm2_text_numeric](../../avm2_text_numeric.cpp).
With no file arguments the test still assembles and runs ABC in memory.

## Build Array method tests

[ArrayMembersMovie.as](demo/ArrayMembersMovie.as) covers strict search,
callbacks on sparse arrays, edits from a callback, predicate short-circuiting,
public shadowing, prototype functions applied to a different receiver and
exception propagation. Sorting checks all five flags, a sparse receiver,
an AS3 comparator that grows the array and typed getters in
[ArraySortRecord.as](demo/ArraySortRecord.as). Use Flex with the Flash Player 9
`playerglobal.swc`.

```sh
./build-array-members.sh /tmp/flashvm-array
```

Pass `ArrayMembers-true.swf` and `ArrayMembers-false.swf` from the output
directory to [flashvm_tests_avm2_array_members](../../avm2_array_members.cpp).
The test compares exact output and execution mode, and verifies that a large
sparse search stops at the instruction limit. It builds the raw ABC cases
in memory, including when started without the Flex movies.

## Build RegExp tests

[RegExpMovie.as](demo/RegExpMovie.as) covers a counted string with NUL,
Unicode casing, a supplementary character, named captures, the global
cursor, split captures, replacement callbacks and the flags exposed by
RegExp. Use Flex with the Flash Player 9 `playerglobal.swc`.

```sh
./build-regexp.sh /tmp/flashvm-regexp
```

Pass both movies to [flashvm_tests_avm2_regexp](../../avm2_regexp.cpp).
The test checks exact output, native entry and collection after playback.
With no file arguments it runs the raw ABC case in memory.

## Build ByteArray tests

[ByteArrayMovie.as](demo/ByteArrayMovie.as) checks both byte orders, binary
I/O interfaces, overlapping ranges, exact UTF-8 and Latin-1 bytes, and zlib.
Build with Flex and the Flash Player 9 `playerglobal.swc`.

```sh
./build-byte-array.sh /tmp/flashvm-bytes
```

Pass both movies to [flashvm_tests_avm2_byte_array](../../avm2_byte_array.cpp).
The test checks exact output and AS3 errors, verifies native entry and runs
collection after playback. With no file arguments it builds the ABC in memory.

## Build AMF tests

[AMFMovie.as](demo/AMFMovie.as) compares AMF0 and AMF3 bytes with independent
wire samples. Decoding checks dense and sparse arrays, shared references,
cycles, strings, sealed fields and nested buffers. One read consumes a
single value. A truncated value raises `EOFError` with the cursor at the
start of the value. Build with Flex and the Flash Player 9 `playerglobal.swc`.

```sh
./build-amf.sh /tmp/flashvm-amf
```

Pass both movies to [flashvm_tests_avm2_amf](../../avm2_amf.cpp). The test checks
the trace and confirms native entry without fallback. With no arguments it
runs a minimal ABC built in memory.

`build-graphics.sh` includes all three fixture pairs. With
`FVM_SWF9_FIXTURES` set to its output directory, CTest runs them as
`flashvm_swf9_ByteArray`, `flashvm_swf9_AMF` and `flashvm_swf9_RegExp`.

## Build Date tests

[DateMovie.as](demo/DateMovie.as) checks a leap date, negative time, calendar
rollovers, string parsing and formatting. It exercises local and UTC fields
and methods. The AMF0 and AMF3 byte samples check the date representation.
AMF3 restores repeated references to the same instance. Build with Flex and
the Flash Player 9 `playerglobal.swc`.

```sh
./build-date.sh /tmp/flashvm-date
```

Pass both movies to [flashvm_tests_avm2_date](../../avm2_date.cpp). It checks
interpreter and native output and runs collection after playback.
`TZ=UTC0` checks zero offsets. `TZ=EST5EDT,M3.2.0/2,M11.1.0/2` checks
300 minutes in winter and 240 in summer. With no arguments the test runs
a minimal ABC built in memory.

## Build Graphics tests

[GraphicsMovie.as](demo/GraphicsMovie.as) draws overlapping shapes, stroked
paths and a translucent fill. The test checks native types, child order,
hidden and removed shapes and the effect of `clear`.
The gradient cases verify color stops, reflected and repeated spread, an interior
focus and linear-light interpolation. They modify the source arrays and
matrix, try invalid replacements, and compare the retained result.
Build with Flex and the Flash Player 9 `playerglobal.swc`.

```sh
./build-graphics.sh /tmp/flashvm-graphics
```

Pass both movies to [flashvm_tests_avm2_graphics](../../avm2_graphics.cpp).
Build FlashVM with [`GRAPHICS_AGG`](../../../cmake/BuildDefinitions.cmake#L7) and [`JIT`](../../../cmake/BuildDefinitions.cmake#L13), such as the
[player-jit.defs](../../../cmake/profiles/player-jit.defs) profile.
The test checks reference pixels through the native renderer after collection.
With no arguments it runs a minimal ABC case that checks `Graphics` identity.

The same build produces two versions of [OrderMovie.as](demo/OrderMovie.as).
Pass them to [flashvm_tests_avm2_display_order](../../avm2_display_order.cpp).
The test inserts a ClipDepth mask and two frames in memory. Pixel checks
compare the chosen order, the mask and a move tag at the original depth.
Without movie arguments the test checks a rejected and retried native transfer.

## Player 9 definitions

The graphics build script emits both `Player9Definitions-*.swf` files.
The trace checks imports, reflection, constant reads, concrete error types,
event fields and redispatch in both execution engines.

```sh
for optimize in false true; do
  flashvm_tests_avm2_timeline --reference \
    "/tmp/flashvm-graphics/Player9Definitions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-definitions.txt 1
done
```

Player9Library-*.swf checks records, typed events, IEventDispatcher,
URLVariables, URI codecs and reflected functions. Repeat the same
command with Player9Library and its [expected trace](demo/player9-library.txt).

[Player9FilterMembersMovie.as](demo/Player9FilterMembersMovie.as) constructs
nine filters and checks computed property reads and writes with a clone
retained across subsequent changes to the original. Its
[trace](demo/player9-filter-members.txt) records one line per completed filter.
[Player9PrimitiveMembersMovie.as](demo/Player9PrimitiveMembersMovie.as)
checks Math edge cases, counted UTF-16, numeric and Boolean conversions,
Array search and callback order. Its [trace](demo/player9-primitive-members.txt)
records the results. Both movies use the two optimization variants above
and run in the default SWF 9 corpus.

[Player9HostMovie.as](demo/Player9HostMovie.as) checks names and domains,
context menus, keyboard and mouse operations, and sampler accounting.
Repeat that command with Player9Host and its [expected trace](demo/player9-host.txt).

[Player9StageMembersMovie.as](demo/Player9StageMembersMovie.as) checks
viewport and content dimensions, child order, cancellable dispatch and the
restricted setters on Stage. [Player9URLRequestMovie.as](demo/Player9URLRequestMovie.as)
checks property defaults, exact method validation and VFS admission errors.
[Player9TextFormatMovie.as](demo/Player9TextFormatMovie.as) checks primitive
and scripted conversions and detached tab positions. The font-enabled
[character test](demo/TextCharactersMovie.as) also verifies that the
TextField reflects the normalized style.

[Player9ServicesMovie.as](demo/Player9ServicesMovie.as) tests legacy XML, a
weak Dictionary, CSS, class aliases, shared services, VFS data, media
defaults and diagnostics. Run the timeline harness with
`--service-reference` and the [expected trace](demo/player9-services.txt).

## Player 9 media and AMF3

[Player9MediaAMFMovie.as](demo/Player9MediaAMFMovie.as) exercises Video,
StaticText, TextSnapshot and the AMF3 callbacks. The graphics build needs
Flex, Player 9 `playerglobal.swc` and Python 3 for the authored text tag.
It produces both optimization variants. Run from the repository root
with the JIT playback harness in PATH.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh /tmp/flashvm-graphics
for optimize in false true; do
  flashvm_tests_avm2_timeline --reference \
    "/tmp/flashvm-graphics/Player9MediaAMF-text-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-media-amf.txt 1
done
```

The [expected trace](demo/player9-media-amf.txt) covers a blank Video's two
sizes, a two-line static label, a writer-selected object cycle, and
externalizable primitive and nested data. The callback stream references
reject calls after the codec returns.

## Player 9 Proxy, Socket and weak listeners

The graphics build produces both versions of [Player9ProxyMovie.as](demo/Player9ProxyMovie.as)
and [Player9WeakMovie.as](demo/Player9WeakMovie.as). Run with hardware-independent
interpreter and JIT checks from the repository root. The redraw command requires
a graphics backend. It compares the viewport border pixels in immediate and
recorded rendering.

```sh
for optimize in false true; do
  flashvm_tests_avm2_timeline --reference \
    "/tmp/flashvm-graphics/Player9Proxy-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-proxy.txt 1
  flashvm_tests_avm2_socket_os_ports "/tmp/flashvm-graphics/Player9Weak-$optimize.swf" redraw
done
```

The [Socket fixture](demo/Player9SocketMovie.as) requires the OS ports profile.
The runner binds a temporary loopback port and compiles that port into the movie.
The VM checks a policy veto and two accepted connections in each available
execution mode. The server verifies the exact request bytes, sends one
byte and waits for the VM to confirm the short read before sending the
rest. The guest closes the first connection and the peer closes the
second. The response covers numbers in little-endian order, counted UTF,
Windows-1251 and values in AMF0 and AMF3.

```sh
python3 flashVM/tests/fixtures/avm2/run_socket_fixture.py \
  --sdk "$FLEX_HOME" --playerglobal "$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
  --optimized false /path/to/flashvm_tests_avm2_socket_os_ports
```

CTest registers both Flex configurations in the SWF 9 corpus for a native
OS-ports build configured with the Player 9 catalogue. The test binary
reports its available execution modes to the loopback runner.

## Building the timeline tests

The same `build-graphics.sh` compiles two Flex optimization settings into
`Timeline-true.swf` and `Timeline-false.swf` from [TimelineMovie.as](demo/TimelineMovie.as).
Pass both movies to [flashvm_tests_avm2_timeline](../../avm2_timeline.cpp).
It adds three frames and two labels in memory. It checks the order of
`enterFrame`, `frameConstructed`, frame scripts and `exitFrame`,
seeks by label and number, stopped playback, listener and script removal,
playback after wrapping and callback lifetime
across collection. With no movie arguments it runs raw ABC. A build with
JIT checks that native code runs. Use `--reference SWF TRACE TICKS` to
compare an existing SWF with its text trace in both engines for the given
number of ticks. The authored source covers offstage frame delivery and
weak callback and receiver lifetime across collection.
[Reference SWFs](../../../doc/SWF9_COMPLETION.md#timeline-benchmark-and-external-corpus) ·
[Timeline contract](../../../doc/avm2-display/README.md#timeline)

The graphics build also places an authored child into frame two of
[LateSeekMovie.as](demo/LateSeekMovie.as). Pass `LateSeek-authored-false.swf`
or its optimized variant with [late-seek.txt](demo/late-seek.txt) and two ticks.
For `LateSeek-chained-false.swf` and its optimized variant, use
[late-seek-chained.txt](demo/late-seek-chained.txt) and two ticks.
The child's `ADDED` handler redirects the parent to frame three and the
target script runs before the first `exitFrame`.

The graphics build also produces `ArrayInheritance-false.swf` and
`ArrayInheritance-true.swf` from [ArrayInheritanceMovie.as](demo/ArrayInheritanceMovie.as).
Pass either movie with [array-inheritance.txt](demo/array-inheritance.txt)
and two ticks. The runner collects between the constructor and the
`enterFrame` listener, then checks the two authored levels, named and
indexed fields, element deletion and length truncation.


For `Playhead-labelled-false.swf` and its optimized variant, compare six
ticks against [playhead.txt](demo/playhead.txt). The Adobe projector trace
records the selected frame and label during `enterFrame` and frame scripts
after stop, play, wrapping and an explicit seek.
[Fixture](demo/PlayheadMovie.as)

For `SealedArray-false.swf` and its optimized variant, compare one tick
against [sealed-array.txt](demo/sealed-array.txt). The Adobe projector trace
covers public reads during `join`, `toString`, `indexOf` and `forEach` plus
native `pop` and `push` on both packed and empty subclasses.
[Fixture](demo/SealedArrayMovie.as)

Run the following outputs of `build-graphics.sh` with
`flashvm_tests_avm2_timeline --reference SWF TRACE TICKS`. Use both
`false` and `true` for the Flex optimization setting.

| SWF | Trace | Ticks | What it checks |
| --- | --- | ---: | --- |
| `BroadcastOrder-{false,true}.swf` | [broadcast-order.txt](demo/broadcast-order.txt) | 4 | Independent registration order for each broadcast, including Stage, reparenting and offstage objects. |
| `WrapPlayback-authored-{false,true}.swf` | [wrap-playback.txt](demo/wrap-playback.txt) | 4 | `numChildren` sees the pending position. Lookup and removal at that position return `null`. The constructed object binds to `arrival`. A departing child finishes its selected script and receives further offstage broadcasts. |
| `SeekPlacement-authored-{false,true}.swf` | [seek-placement.txt](demo/seek-placement.txt) | 5 | An explicit `enterFrame` seek replaces a native slot, resumes a stopped timeline and preserves the new child through the next broadcast. |
| `NamedPlacement-authored-{false,true}.swf` | [named-placement-trace.txt](demo/named-placement-trace.txt) | 4 | Addition and removal listeners read the named slot, parent, root, Stage, child count, ancestry and name lookup during natural playback and an explicit seek. |
| `RemovalReentry-authored-{false,true}.swf` | [removal-reentry.txt](demo/removal-reentry.txt) | 4 | A removal listener seeks to frame one. The outer seek then publishes frame three and runs its frame script. |
| `ArrayMutation-{false,true}.swf` | [array-mutations.txt](demo/array-mutations.txt) | 1 | Length-only construction, index and name writes, `slice`, `splice` and own property queries on sealed and dynamic subclasses. |
| `PropertyEnumeration-{false,true}.swf` | [property-enumeration.txt](demo/property-enumeration.txt) | 1 | Public property flags, declared fields, named Array properties and the enumeration of indexed elements. The fixture checks the arity and the detached prototype method, direct calls and computed keys. |
| `PrototypeMembership-{false,true}.swf` | [prototype-membership.txt](demo/prototype-membership.txt) | 1 | `isPrototypeOf` over Object, Array and authored classes, including omitted arguments, primitive candidates and calls with a supplied receiver. |
| `GeometryMethods-{false,true}.swf` | [geometry-methods.txt](demo/geometry-methods.txt) | 1 | Point distance, interpolation, polar conversion and string form, plus containment, inflation and translation of Rectangle. Checks extracted methods and argument errors. |

## Scenes and events

The same `build-graphics.sh` builds `Scenes-{true,false}.swf` and
`Events-{true,false}.swf` from [ScenesMovie.as](demo/ScenesMovie.as)
and [EventsMovie.as](demo/EventsMovie.as). Pass both builds for each
source to [flashvm_tests_avm2_scenes](../../avm2_scenes.cpp) and
[flashvm_tests_avm2_display_events](../../avm2_display_events.cpp)
respectively. The first test adds 133 frames, two scenes and labels in
memory, and checks malformed tags. The second test exercises Stage,
native resize, capture and bubble phases, tree edits during delivery
and default cancellation. Both engines check the same expected trace.
[Reference](../../../doc/AVM2_SCENES_EVENTS.md)

The script also builds the Input, Focus, Lifecycle, AuthoredEvents and LoaderEvents
movies. Pass the output directory to
[`flashvm_tests_avm2_input`](../../avm2_input.cpp). It drives the public input
entry points, projects placement/move/removal tags and loads a movie from a
test VFS. Each source is compiled with and without optimization. Both engines
compare the traces. JIT builds also check native entries and fallback counts.
[FocusMovie.as](demo/FocusMovie.as) checks pointer focus transfer, veto and redirection.
Run `flashvm_tests_avm2_focus_same_tab` with `FocusSameTab-true.swf`
and `FocusSameTab-false.swf` to check a single Tab candidate. The preview
bubbles through Stage when the candidate already has focus. The fixture
cancels a forward Tab and changes focus from an ensuing Shift+Tab handler.
[FocusSameTabMovie.as](demo/FocusSameTabMovie.as) · [Tab host test](../../avm2_focus_same_tab.cpp)

## Bitmaps and timers

The same build script compiles [BitmapsMovie.as](demo/BitmapsMovie.as) and
[TimersMovie.as](demo/TimersMovie.as) with and without optimization. Pass
the results to the built test executables.

```sh
flashvm_tests_avm2_bitmaps /tmp/flashvm-graphics/Bitmaps-*.swf
flashvm_tests_avm2_timers /tmp/flashvm-graphics/Timers-*.swf
```

The [bitmap test](../../avm2_bitmaps.cpp) checks ARGB values, region operations,
transforms, bounds, hit tests and rendered pixels across three frames. The
[timer test](../../avm2_timers.cpp) checks callback arguments, cancellation,
deadline changes, typed events, redraw and clock hints. Both run collection,
interpreter and JIT checks. Without movie arguments CTest skips both tests.
[API guide](../../../doc/AVM2_BITMAP_TIMER.md)

## SWF loaded within a task

`build-worker-domains.sh` builds `WorkerReturnedPlans` with both Flex
optimization settings. CTest verifies Loader event delivery inside a task,
return of an instance with its class and bound method, and reuse of the
graph in a second task. [Movie source](demo/WorkerReturnedPlansMovie.as)

Both worker-domain movies exchange class-typed references between local
AVM2 heaps. The returned-plan fixture checks instance and static
declarations, rejection of a nonportable initial value and rejection of a
replacement whose newly loaded class is missing at another holder. The
domain fixture checks the same-name class from an unrelated domain and a
valid subclass replacement, then returns the lease in a result and through
a local channel.
[Cross-domain movie](demo/WorkerDomainsMovie.as) · [Expected trace](demo/worker-domains.txt)

`LexicalRef-*.swf` uses the external Flex `Ref` declaration to look up slots
that Flex put in method activations. It checks writes through two references,
shadowing, `with`, const rejection and closure lifetime after the method returns.
[Movie](demo/LexicalRefMovie.as) · [Expected trace](demo/lexical-ref.txt)

The same builder emits `WorkerLifetime-*.swf`,
`WorkerLifetimeBranch-*.swf` and `WorkerLifetimeLeaf-*.swf`. The top movie
loads the branch, which loads the leaf through a second VFS request. The
leaf launches a worker on an empty local Channel. The owner waits for a
live Ref to confirm that the worker entered its engine, then unloads the
outer Loader. The test observes cancellation, checks that the retired
movie's completion callback stays suppressed, and receives one host-owned
frame event from the retained leaf. Run both Flex variants with
`ctest -R '^flashvm_swf9_WorkerLifetime_' --output-on-failure`.
[Owner fixture](demo/WorkerLifetimeMovie.as) · [Expected trace](demo/worker-lifetime.txt)

## Text and focus

`build-graphics.sh` produces `Text-true.swf` and `Text-false.swf` from
[TextMovie.as](demo/TextMovie.as). Build with FONTS, GRAPHICS_AGG and JIT.
Pass a TrueType font file and both movies to the
[text test](../../avm2_text.cpp).

```sh
flashvm_tests_avm2_text /path/to/DejaVuSans.ttf /tmp/flashvm-graphics/Text-*.swf
```

The check verifies UTF-16 offsets, visual line breaks and wrapping, applied
formats, metrics, the field's position on Stage and real glyph and background
pixels in both engines. In font-enabled raster profiles the SWF 9 corpus
runs it with the bundled `geometry.ttf`.
The [input movie](demo/InputMovie.as) verifies focus transitions and the
class lookup functions. [Text and class lookup](../../../doc/AVM2_TEXT_REFLECTION.md)

[TextSelectionMovie.as](demo/TextSelectionMovie.as) checks ranges on both
sides of a surrogate pair, a bound `setSelection` call and range retention
when focus moves between fields. Run both Flex optimization variants with
the same font-enabled executable.

```sh
flashvm_tests_avm2_text --selection /path/to/DejaVuSans.ttf /tmp/flashvm-graphics/TextSelection-*.swf
```

[RollMovie.as](demo/RollMovie.as) is built by the same graphics script.
Pass its output directory to `flashvm_tests_avm2_input`. The trace checks
parent and sibling transitions, non-bubbling events and `relatedObject`.
The same command checks [DoubleClickMovie.as](demo/DoubleClickMovie.as)
for the event order, disabled targets, bubbling and release on a different
target.

## Embedded fonts

From the repository root, use the same Flex and Player 9 SWC environment.
Build the text profile and compile matching client and font-library SWFs.

```sh
cmake -S flashVM -B build/text -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs"
cmake --build build/text --target flashvm_tests_avm2_text
flashVM/tests/fixtures/avm2/build-fonts.sh build/text/fonts
build/text/flashvm_tests_avm2_text --registered-fonts flashVM/tests/fixtures/geometry.ttf \
  build/text/fonts/Font-false.swf build/text/fonts/FontLibrary-false.swf \
  build/text/fonts/Font-true.swf build/text/fonts/FontLibrary-true.swf
```

[FontLibraryMovie.as](demo/FontLibraryMovie.as) exercises linked regular and
bold faces, glyph coverage, read-only properties, registration and enumeration
order. The fixture supplies Flex's generated subclasses with a [small
FontAsset base](font-support/mx/core/FontAsset.as). [FontMovie.as](demo/FontMovie.as)
loads the library and unloads it before selecting a registered font. The
test collects between ticks and checks that the library domain is gone and
the glyph pixels still render in the host MovieClip. Each pair runs in the
interpreter and JIT. [AS3 Font API](../../../doc/AVM2_TEXT_REFLECTION.md#embedded-font)

## XML and authored media

The graphics build also compiles [XmlMovie.as](demo/XmlMovie.as) with and
without Flex optimization. The E4X regression checks selection, detached
copies, parent lookup and child indices. Its in-memory ABC also checks
`checkfilter` with XML and Number. Pass both movies to the regression. The
media test builds its own SWF 9 in memory and checks the timeline's
PCM samples and ScreenVideo pixels. Use JIT to exercise both engines.

```sh
flashvm_tests_avm2_xml /tmp/flashvm-graphics/Xml-*.swf
flashvm_tests_avm2_media
```

[E4X test](../../avm2_xml.cpp) · [Media test](../../avm2_media.cpp) · [Scalar ABC build example](../../../../fir/v1/doc/fir1_abc.md)

## Tab navigation and loaded images

The same build produces [TabMovie.as](demo/TabMovie.as) and
[LoaderImageMovie.as](demo/LoaderImageMovie.as). Run the harness with the
matching Tab and LoaderImage movies for each optimization option.
It sends Tab in both directions and checks cancellation, explicit order,
subtree exclusion and document-level traversal through `Stage.tabChildren`.
It also supplies a PNG and a truncated replacement
through VFS. The image-enabled profile checks two RGBA pixels and the order
of Loader events. The profile without image codecs checks the I/O error.
[Host regression](../../avm2_tab_image.cpp)

The [scalar operator fixture](scalar/operators.as) can be built through
the IDE host driver with AS3 and `--swf9`. The unoptimized FWS and optimized
CWS must print the same lines as [operators.txt](scalar/operators.txt).
Pass each expected text and SWF pair to `flashvm_tests_avm2_scalar_build`.
[FIR workflow](../../../../fir/v1/doc/fir1_abc.md)

## Memory Loader and source debugging

Run [build-loader-bytes.sh](build-loader-bytes.sh) with an output directory
and the Flex environment used above. Pass the resulting
`LoaderBytes-true.swf` and `LoaderBytes-false.swf` to
[`flashvm_tests_avm2_loader_bytes`](../../avm2_loader_bytes.cpp).
The same build with its default child movie emits `LoaderDomain-{false,true}.swf`.
Pass each to `flashvm_tests_avm2_timeline --reference SWF TRACE 4` with
[loader-domain.txt](demo/loader-domain.txt). The child constructor observes
its definition through `currentDomain`. The two loaders select and retain
distinct application domains even if the caller changes one LoaderContext
after submitting its request.

| Movie from the same build | Expected trace | Ticks |
| --- | --- | --- |
| `SharedLoaderDomain-{false,true}.swf` | [shared-loader-domain.txt](demo/shared-loader-domain.txt). Two SWFs share an imported class. The peer checks typed slots and catches, public field and accessor reads and writes, computed names, bound methods, inheritance within the provider, static members and a rejected write to a constant. The root constructs and calls the retained class after unload. | 4 |
| `LoaderMetadata-{false,true}.swf` | [loader-metadata.txt](demo/loader-metadata.txt) with image codecs, or [loader-metadata-no-images.txt](demo/loader-metadata-no-images.txt) for the codec-free profile. | 5 |

`build-graphics.sh` also emits `DispatcherTarget-{false,true}.swf`.
Run the same trace checker for one tick using
[dispatcher-target.txt](demo/dispatcher-target.txt). It records delegated
target and bubble delivery, listener queries and cancellation on redispatch.

`EventSubclass-{false,true}.swf` uses the same one-tick trace checker with
[event-subclass.txt](demo/event-subclass.txt). The film checks virtual cloning,
nested dispatch through `IEventDispatcher`, `uint` progress accessors, and
computed reads of the Player 9 `Event` and `EventPhase` constants.
[EventSubclassMovie.as](demo/EventSubclassMovie.as)

Build [DebugMovie.as](demo/DebugMovie.as) with Flex debug information.
Compile [compile-debug.b](scalar/compile-debug.b) with the DisVM Limbo
compiler and run it alongside [control.as](scalar/control.as).
It emits the SWF 9 bytes as hex through the native compiler service.
Pass the Flex and decoded DisVM movies to
[`flashvm_tests_avm2_source_debug`](../../avm2_source_debug.cpp).

## ASC named-package document classes

When compiling a single document class from a named package, supply its dotted name explicitly. ASC emits the compiled class as declared; SWF SymbolClass must use the fully qualified name, not merely the source file stem. The existing default is retained for classes in the default package. The argument cannot be used with multiple input sources or with vector oracles.

For the legacy filter movie, from the repository root:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --swf-version 9 --ticks 4 --document-class demo.FiltersMovie flashVM/tests/fixtures/avm2/demo/FiltersMovie.as
```

Compare the [seven expected trace lines](demo/FiltersMovie.trace.txt), on both native execution engines and both ASC optimization modes. This tests the same source as the Flex fixtures, but does not replace the Flex pipeline and its pixel-level assertions.

## Filters and numeric functions

The same script builds [FiltersMovie.as](demo/FiltersMovie.as) and
[NumberMovie.as](demo/NumberMovie.as). Pass the `Filters-*.swf` files to
`flashvm_tests_avm2_bitmaps` after `--filters`. The test checks pixels,
all nine constructor types, copying of filter values and the cache setting
after removing the filters.
Pass `Bitmaps-*.swf` before `--filters` to verify clipped pixel reads,
little-endian writes, partial EOF and rendering from shared BitmapData.
[BitmapsMovie.as](demo/BitmapsMovie.as)

Pass [prototype.txt](demo/prototype.txt) and each `Prototype-*.swf` as a
pair to `flashvm_tests_avm2_scalar_build`. This checks `instanceof`, typed
tests on builtins and user interfaces, and the error IDs.

Pass [number.txt](demo/number.txt) and `Number-true.swf` as a pair to
`flashvm_tests_avm2_scalar_build` and repeat for `Number-false.swf`.
This covers parsed prefixes, embedded NUL, radix and argument count errors
in both execution modes.
## Linked E4X project

[FilterProject.as](demo/FilterProject.as) consumes XML from
[FilterCatalog.as](demo/FilterCatalog.as) and creates two pointer targets.
`build-filter-project.sh OUTPUT_DIR` uses `FLEX_HOME` and `PLAYERGLOBAL_HOME`
to build both optimization modes with debug lines. Pass the output directory
as the second directory to `flashvm_tests_avm2_input`. The two SWFs can also
follow the Flex and Coco/R debug movies in `flashvm_tests_avm2_source_debug`
to check a breakpoint and one step on the predicates.

## Runtime superclass names

[RuntimeSuperMovie.as](demo/RuntimeSuperMovie.as) exercises a runtime
Namespace with both a literal name and a computed key. The derived instance
has its own getter, setter and methods. Explicit `super` reads, writes and
calls use the base definitions, and the final ordinary call uses the child.

From this directory, build both variants with Flex and the Player 9 SWC.
Set `FVM_TEST_BUILD` to the FlashVM test build directory.

```sh
out=$(mktemp -d)
printf '%s\n' '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>' > "$out/flex.xml"
for optimize in false true; do
  "$FLEX_HOME/bin/mxmlc" -load-config="$out/flex.xml" -compiler.source-path=. \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -target-player=9.0.0 -swf-version=9 -compiler.omit-trace-statements=false \
    -compiler.optimize="$optimize" -output="$out/runtime-super-$optimize.swf" \
    demo/RuntimeSuperMovie.as
  "$FVM_TEST_BUILD/flashvm_tests_avm2_timeline" --reference \
    "$out/runtime-super-$optimize.swf" demo/runtime-super.txt 1
done
```

The test runs each SWF in both engines and compares the [trace](demo/runtime-super.txt).

## Computed namespace sets

[ComputedNamespaceMovie.as](demo/ComputedNamespaceMovie.as) exercises
literal and computed names with custom namespace candidates. It checks
nearest and ambiguous declarations, base reads and writes, static slots,
accessors and public dynamic fallback. The Dictionary test distinguishes
two QName objects with identical names.

Use the [runtime superclass build command](#runtime-superclass-names).
Replace the source with `demo/ComputedNamespaceMovie.as` and the expected
trace with [computed-namespaces.txt](demo/computed-namespaces.txt). Both Flex
optimization variants run in both engines.

## Native AS3 project

[Main.as3](project/Main.as3) imports [Quote.as3](project/Quote.as3), which calls
[UnitPrice.as3](project/UnitPrice.as3). The [Dis fixture](../../../../ide/dis/examples/as3-project/main.b)
builds both optimized and debug variants. Playback tests compare the
[trace](project/trace.txt) and source stepping across files. The Loader fixture
can embed the generated project as its child by giving its path as the second
argument to `build-loader-bytes.sh`. Pass `--project` to
`flashvm_tests_avm2_loader_bytes` for that child trace.

[Document.as3](project/Document.as3) declares a native document class and
draws a rectangle. A two-frame copy adds the `second` label and runs
[FrameArrival.as3](project/FrameArrival.as3) on that frame. The worker also
builds an unnamed-package Sprite with an implicit constructor. Run
[test_as3_project.py](../../../../disVM/runtime/test_as3_project.py) with
the built Dis runtime, this `project` directory, `--jit` or `--no-jit`, and
an output directory. Pass `Document.swf`, `Document-debug.swf`,
`Document-labeled.swf` and `DefaultSprite.swf` in that order to
`flashvm_tests_avm2_native_document`. The test checks the playhead, callback,
pixels after GC and native entry counters. Use `--document` for source
stepping with the debug source index and for the Loader fixture embedding
`Document.swf`.

[StatefulDocument.as3](project/StatefulDocument.as3) adds ordered constructor
and method bodies, tested Number defaults and a bound private frame handler.
[StatefulDocument.swlp](project/StatefulDocument.swlp) supplies two scenes
and an authored sprite. The Dis worker links this plan to the project. Pass
the corresponding three StatefulDocument variants with `--scene` to check
the sprite as well as code-generated Graphics. Use `--members` for a source
step from the constructor into its instance method and the imported library.
## Player 9 optional services and character sets

[Player 9 host contract](../../../doc/FVM_PLAYER9_SET_CALLBACK.md) ·
[Контракт хоста Player 9](../../../doc/FVM_PLAYER9_SET_CALLBACK.ru.md)

Build FlashVM with tests enabled, then use an installed Apache Flex SDK and
the Player 9 SWC. The charset fixture compiles optimized and unoptimized
SWFs, verifies all 256 byte values for each single-byte mapping against
Python and checks explicit UTF byte order, an unknown label fallback,
a counted zero byte and cursor preservation after EOF. The native host
fixture exercises all 15 callback operations. Its PrintJob backend captures
two page values and verifies their order and the inactive-job error.

Соберите FlashVM с тестами и укажите установленный Apache Flex SDK и SWC
Player 9. Проверка кодировок собирает оптимизированный и неоптимизированный
SWF, сравнивает все 256 байт каждой однобайтовой таблицы с Python, проверяет
порядок байтов UTF, неизвестное имя, нулевой байт и сохранение позиции
при EOF. Нативная проверка охватывает все 15 операций обработчика. Её
провайдер PrintJob проверяет порядок двух страниц и ошибку закрытого задания.

```sh
export FLEX_HOME=/path/to/flex
export PLAYERGLOBAL_HOME=/path/to/playerglobal
playerglobal="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc"
build="$PWD/build/flashvm"
demo=flashVM/tests/fixtures/avm2/demo
cmake --build "$build" --target flashvm_tests_avm2_timeline flashvm_tests_avm2_player9_host
python3 flashVM/tests/fixtures/avm2/run_charset_fixture.py \
  --mxmlc "$FLEX_HOME/bin/mxmlc" --playerglobal "$playerglobal" \
  "$build/flashvm_tests_avm2_timeline"
printf '%s\n' '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>' > "$build/player9-flex.xml"
"$FLEX_HOME/bin/mxmlc" -load-config="$build/player9-flex.xml" \
  -compiler.external-library-path="$playerglobal" \
  -compiler.source-path=flashVM/tests/fixtures/avm2 \
  -compiler.omit-trace-statements=false -compiler.compress=false \
  -target-player=9.0.0 -swf-version=9 -output="$build/Player9Optional.swf" \
  "$demo/Player9OptionalMovie.as"
"$build/flashvm_tests_avm2_timeline" --reference \
  "$build/Player9Optional.swf" "$demo/player9-optional.txt" 1
"$build/flashvm_tests_avm2_player9_host" "$build/Player9Optional.swf"
```

## E4X qualified names and namespace edits

The graphics build compiles [E4XNamespaceMovie.as](demo/E4XNamespaceMovie.as)
with and without Flex optimization. The trace checks URI shadowing, runtime
namespace and local-name operands, attribute and descendant selection,
qualified predicates, namespace inspection, child replacement and deletion,
fixed namespaced traits and Proxy dispatch. The final lines test a rejected
namespace operand and separate defaults in the caller, callee and closure.
The ABC CTest also covers the SETS_DXNS flag, pushnamespace and runtime name
stack underflow.

Сборка графических проверок компилирует SWF с оптимизацией Flex и без неё.
Трасса сверяет переопределение URI, операнды пространства и имени со стека,
атрибуты и потомков, квалифицированные фильтры, чтение Namespace, замену
детей, трейты и Proxy. Последние строки сверяют неверный операнд Namespace
и настройки пространства у вызывающего, метода и замыкания.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XNamespace-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-namespace.txt 1
done
```

## E4X settings and retained node kinds

[E4XSettingsMovie.as](demo/E4XSettingsMovie.as) compares snapshots with direct
property writes, checks the default and retained parser modes, and checks
serialization and namespace editing on the existing tree. Run both Flex
builds against the [reference trace](demo/e4x-settings.txt).

[E4XSettingsMovie.as](demo/E4XSettingsMovie.as) проверяет снимки настроек,
присваивания, сохранение комментариев и инструкций, сериализацию и правку
пространств. Обе сборки Flex сверяются с [трассой](demo/e4x-settings.txt).

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XSettings-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-settings.txt 1
done
```

## E4X prototype overrides

[E4XPrototypeMovie.as](demo/E4XPrototypeMovie.as) replaces, deletes and
restores methods of the XML and XMLList prototypes. The trace checks the
receiver of public calls, selection of an explicit AS3 intrinsic, direct
child reads and the error for a noncallable prototype property.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XPrototype-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-prototype.txt 1
done
```

## E4X bindings and lexical lookup

[E4XBindingMovie.as](demo/E4XBindingMovie.as) tests prefix rebinding with live
attribute keys, default namespace changes, appending through filtered lists,
String calls on simple XML and an ABC runtime namespace in a class scope.
It also checks prototype calls and receiver binding, the separation of
XML member lookup from child selection, captured attribute keys and CDATA.

Проверка также охватывает вызовы через прототипы, привязку получателя,
поиск членов XML и дочерних узлов, захват ключа атрибута и CDATA.

Build both variants with `build-graphics.sh` and compare against
[e4x-binding.txt](demo/e4x-binding.txt) in both engines.

```sh
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XBinding-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-binding.txt 1
done
```

## E4X namespace sets and computed globals

[E4XNamespaceSetMovie](demo/E4XNamespaceSetMovie.as) checks literal, computed
and descendant queries, XML addition, edits, whitespace and processing
instructions. [RuntimeGlobalMovie](demo/RuntimeGlobalMovie.as) reads and writes
a variable, calls a function and verifies a constant in separate ABC scripts.
An absent declaration raises ReferenceError 1065. Build both Flex variants and
compare the traces.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XNamespaceSet-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-set.txt 1
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/RuntimeGlobal-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/runtime-global.txt 1
done
```

## E4X selection origins and attribute names

[E4XOriginMovie](demo/E4XOriginMovie.as) exercises retained attribute renaming,
safe prefix selection, creation through empty attribute queries and resolving
missing children before a write. It checks matching a node added after a query,
rejecting an ambiguous creation and extending the results of several direct
selection methods. [XML API and supported scope](../../../doc/AVM2_XML.md) ·
[Expected output](demo/e4x-origin.txt)

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for opt in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XOrigin-$opt.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-origin.txt 1
done
```

## E4X live selections

[E4XSelectionMovie](demo/E4XSelectionMovie.as) compares names, node identity
and parents before and after modifying qualified attributes. It checks named
deletion in multiple elements, appending to a direct named child selection,
and normalization of text held in XMLList order. The expected trace also
checks ambiguous assignment and whitespace in detached lists.
[XML API and supported scope](../../../doc/AVM2_XML.md) · [Expected output](demo/e4x-selection.txt)

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for opt in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XSelection-$opt.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-selection.txt 1
done
```

## E4X tree editing

[E4XTreeEditMovie.as](demo/E4XTreeEditMovie.as) verifies position-based
insertion and replacement, names and namespace bindings, indexed XMLList
changes and text normalization. The trace distinguishes live and copied
nodes and checks the errors for a cycle and an invalid name.

[E4XTreeEditMovie.as](demo/E4XTreeEditMovie.as) проверяет вставку и замену
детей, имена и пространства, индексы XMLList и нормализацию текста.
Трасса сверяет идентичность узлов и ошибки для цикла и неверного имени.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XTreeEdit-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-tree-edit.txt 1
done
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `GRAPHICS_AGG` | DEFS switch | [cmake/BuildDefinitions.cmake:7](../../../cmake/BuildDefinitions.cmake#L7) |
| `JIT` | DEFS switch | [cmake/BuildDefinitions.cmake:13](../../../cmake/BuildDefinitions.cmake#L13) |
<!-- source-links:end -->

# SWF 10–24 progress

[Русский](SWF13_3D_PROGRESS.ru.md) · [Roadmap R01–R25](SWF13_3D_ROADMAP.md)

## 0.2505 — R05 · Matrix3D, perspective and homogeneous projection

[Matrix3D](../src/avm2/matrix3d.cpp) now has binary32 column-major
coefficients, independent rawData and position objects, determinant,
clone, identity, transpose and inversion. Singular inversion leaves
the matrix unchanged. Append and prepend support full matrix
composition, translation, scale and rotation with an optional pivot.
transformVector, deltaTransformVector and transformVectors use the
same numeric implementation from both execution engines. The
[math layer](../src/avm2/matrix3d_math.cpp) preserves fractional
coordinates and the homogeneous row for general 4x4 products.

The standalone [PerspectiveProjection](../src/avm2/perspective.cpp)
starts with a horizontal field of view of 55 degrees on a 500-pixel
surface, a copied Point center and mutually converted focal length
and angle. Invalid limits produce #2182 or #2186, null center produces
#2007. toMatrix3D returns a fresh matrix with depth in the homogeneous
coordinate. The center is reserved for applying the camera to the
display tree in R06.

[Utils3D](../src/avm2/utils3d.cpp) implements projectVector and
projectVectors for typed numeric buffers. It preserves the input UV
coordinates, writes the reciprocal homogeneous depth in T and
grows short nonfixed destinations. Nulls, type errors and fixed
short buffers are checked.

Reproduce with the SWF 10 profile and pinned ASC checkout of 0.2504.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Matrix tests](../tests/avm2_matrix3d.cpp) check 32 traces and eight
errors, including singular matrices and rotations around nonzero pivots.
[Projection tests](../tests/avm2_projection.cpp) compare four focal
lengths with the [independent reference output](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
four traces and six errors. [Utils3D tests](../tests/avm2_utils3d.cpp)
check seven traces and five errors, including the recorded
[projection values](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
All three check SWF 10 admission and native entries when JIT is available.
The original [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) and
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as) also
exercise real ASC-generated ABC in both modes.

R05 remains partial: decomposition, recomposition, orientation,
interpolation and aiming are still open in this version. R06 scene
integration and inverse hit testing, GPU rendering, remaining APIs
and exhaustive nonfinite behavior have not been accepted.

Local Linux x86-64 headless verification passed 26 executables and
36 ASC playbacks (nine cases, two optimization settings, two engines).
The new sources passed strict C++98 syntax checks with warnings as errors.

[GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **411 passed, 16 skipped and zero failed
out of 427** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2504 — R04 and R05 · ASC, weak Dictionary values and Vector3D

The independent [ASC tests](../tests/fixtures/avm2/swf10/run_asc_trace.py)
exposed a runtime lookup failure (#1065) when the compiler emits a
Multiname containing the public, AS3 and __AS3__.vec namespaces.
[Factory lookup](../src/avm2/builtin_names.cpp) now recognizes the package
in a set before applytype. Static TypeName binding still checks a qualified
base. Deleting a numeric Vector property reports success while keeping the
dense element. Reference searches accept an Object probe.

A weak [Dictionary](../src/avm2/library_dictionary.cpp) previously kept
its value alive even after the key expired. After final marking, the
[owner sweep](../src/gc/common/weak_object.cpp) drops the private pair's
value edge. An otherwise unreachable value can be reclaimed on the next
collection. A strong path from the value back to the key still keeps it
alive. [The test](../tests/avm2_dictionary_gc.cpp) covers both engines,
both collectors, both string policies, finalizer revival, reuse and teardown.
The isolated GC change reproduced the old failure and passed ASan/UBSan
on Linux x86-64 with leak detection disabled.

[Vector3D](../src/avm2/vector3d.cpp) exposes x/y/z/w, length, lengthSquared,
three shared axes, clone, toString and spatial operations including dot and
cross products, normalization, projection, angle and distance. Its
[math](../src/avm2/vector3d_math.cpp) preserves fractional coordinates.
The asymmetric fourth-coordinate nearEquals test follows
[recorded Player output](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
The [SWF fixture](../tests/avm2_vector3d.cpp) compares 43 traces and
seven errors per engine, checks GC and rejects SWF 9. `Vector.<Vector3D>`
adds nullable typed elements, exact class identity and checked assignments.
AMF3 for that additional specialization, other classes, full namespace
precedence and later Player APIs remain open. R04 and R05 are partial.

Reproduce with the player-images profile below, Java and Python 3.
Only compile-time imports use the pinned Ruffle sources. The VM loads
the generated test SWFs, never the import library. Original documents
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) and
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) run alongside
four external reference cases. No external binaries are vendored.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Local Linux x86-64 headless verification passed 23 executables and
24 ASC playbacks (six cases, two optimization settings, interpreter
and native JIT). This checks compiler-generated ABC against expected
traces, without claiming an Adobe playerglobal or hardware GPU check.

[GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **408 passed, 16 skipped and zero failed
out of 424** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2503 — R04 · Vector callbacks, splice and sort

[Callbacks](../src/avm2/vector_callbacks.cpp) implement map, filter, some,
every and forEach. They snapshot the initial length, read each element
live and root the current item, index, receiver, callback result and
unpublished output. Predicate methods use strict Boolean results.
A direct SWF 10 AS3::map call executes the callback and yields undefined.
The public map returns a new Vector with the input specialization.

[Splice](../src/avm2/vector_splice.cpp) returns a variable-length Vector
of the removed items. It supports negative offsets and delete counts.
The historical SWF 10 behavior allows splice to resize a fixed Vector,
preserving its fixed flag. Coercion can run user code after the tail moves,
so the destination is checked again for each insertion.
[Sort](../src/avm2/core_calls.inc) reuses the [Array ordering code](../src/avm2/array_sort.cpp)
for numeric, text, descending, unique, index and comparator modes. Direct
AS3::sort returns the receiver. Both engines use the existing shared
AVM2 handlers. The SWF admission ceiling is unchanged.

Behavior references include [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
and [AVMPlus version switches](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
The [callback](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
and [sorting](../tests/avm2_vector_sort.cpp) tests use original SWF 10 bytecode.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Local Linux x86-64 runs passed in the interpreter and native JIT,
including 13 callback movies, 16 splice traces, four splice faults,
GC, mutation during conversion, throw propagation and work limits.
Separate coverage is still needed for extracted AS3 namespace closures,
mixed namespace sets, independent compiler output, exact sort tie order
and further Vector element types. R04 remains open.

[GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **406 passed, 16 skipped and zero failed
out of 422** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2502 — R04 · Vector conversions, methods, enumeration and AMF3

[Class conversion](../src/avm2/vector_conversion.cpp) preserves identity
and fixed length for the same specialization. For a different Vector,
Array or indexed object it reads length once, then fetches and coerces
each element into a rooted, variable-length result. The four call forms
share the [AVM2 C ABI](../src/avm2/handlers.cpp) in both execution modes.
[Live enumeration](../src/avm2/enumeration.cpp) uses one-based cursors,
numeric zero-based keys and current values. Shrinking terminates stale cursors.

[Front edits](../src/avm2/vector_value.cpp) add shift and unshift.
[Sequence methods](../src/avm2/vector_methods.cpp) add reverse, slice,
concat, indexOf, lastIndexOf, join, toString and toLocaleString.
SWF 10 concat appends argument blocks in reverse order. The
[AVMPlus implementation](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as)
documents these legacy semantics. Join bounds recursion and preserves NUL bytes.

ByteArray AMF3 [reading](../src/avm2/amf3_read_vector.inc) and
[writing](../src/avm2/amf3_write_vector.inc) cover markers 0x0d–0x10,
big-endian numbers, fixed length, object and string references and cycles.
The object marker distinguishes wildcard (*) from unnamed Object.
A known SWF 10 or later script is required. Other class aliases, AMF0,
unversioned SOL and transports remain outside this support.

Use the player-images profile below and run the [collection](../tests/avm2_vector_collections.cpp),
[method](../tests/avm2_vector_methods.cpp) and [wire](../tests/avm2_vector_amf.cpp) fixtures.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Local Linux x86-64 headless tests passed in the interpreter and native
JIT without fallback. Collection and method fixtures compare 19 and 28
traces, five and three errors per mode, and a work limit. The AMF3 fixture
checks independent bytes, GC, truncation, bounds and the SWF 9 rejection.
R04 remains open for callback methods, splice, sort, other element classes,
nested specializations, compiler coverage and independent SWFs.

[GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
ran the same runtime and test sources on Linux x86-64 and ARM64.
Each architecture recorded **403 passed, 16 skipped and zero failed
out of 419** in the selected AVM2, SWF, image, worker, channel and mutex
regressions. Both jobs confirmed native JIT in the new fixtures.

## 0.2501 — R04: five Vector specializations and applytype

[Vector type binding](../src/avm2/vector_types.cpp) resolves the built-in
`__AS3__.vec::Vector` factory and statically named `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>` and `Vector.<Object>`.
ABC applytype (0x53) uses the same [C ABI call handler](../src/avm2/handlers.cpp)
from the interpreter and native JIT. Each specialization has its own class
token and exact reference type; `Vector.<*>` and `Vector.<Object>` are distinct.
Unimplemented element class parameters are not silently equated to Object.
The linker and builtin class materialization gate the new feature to SWF 10.

[Dense storage](../src/avm2/vector_value.cpp) supports construction with
length/fixed, canonical unsigned index reads and writes (including an append
at length), length/fixed accessors, push and pop. Numeric elements initialize
to zero; reference elements initialize to null. Assignment uses the existing
AS3 coercion, and push stages rooted converted values before resizing.
The shared [GC edge visitor](../src/gc/common/edges.cpp) traces managed
elements and strings. Capacity growth and copying charge the existing
configured memory limit and execution work scope. The native implementation
is original; [AVMPlus Vector semantics](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
were consulted for default values, fixed length and empty pop behavior.

[The executable fixture](../tests/avm2_vector.cpp) exercises five type
identities, 20 trace values, typed global slots, seven runtime error paths,
version/stack admission and collection with live object/string elements.
Build and run using the player-images profile below:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Validation: local C++98 syntax checks, including -Wall/-Wextra on the new
units, passed. A standalone ASan/UBSan check of fixture ABC structure and
static type mapping also passed (leak detection unavailable locally).
[Native CI run 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
passed the three specialized Vector, TypeName and domain-memory tests
and the selected SWF/AVM2/codecs/worker/channel/mutex regressions on
Linux x86-64 and ARM64: **400 passed, 16 skipped, zero failed out of 416**
per architecture. The specialized fixture confirmed native JIT and zero
fallbacks. The verification branch contains identical runtime/test files.
This is a subset: class application to other authored/native reference types,
nested runtime specializations, casting from other containers, other Vector
methods, enumeration, AMF3 Vector serialization and compiler lowering remain
open. R04 is not complete.

## 0.2500 — R04: bounded ABC TypeName parsing

The ABC 46.16 reader now retains the base and single argument of a TypeName
instead of skipping its operands. It checks arity, nonzero base and both pool
indices, and accepts argument zero for the wildcard type. [Name graph validation](../src/avm2/generic_names.cpp)
accepts forward references, rejects a parameterized base and detects cycles
in the argument graph in linear time without recursion. The transient mark
array is bounded by the ABC allocation allowance. The movie linker admits
these records from SWF 10; SWF 9 returns UNSUPPORTED. TypeName parsing is a
prerequisite, not a claim that runtime Vector types are available. Runtime
class binding, applytype, typed Vector operations and AMF3 remain open.

[The fixture](../tests/avm2_generic_names.cpp) checks five retained links,
eight malformed records, 6000-node forward and cyclic chains, budget handling,
SWF 9/10 admission, and actual execution of an initializer with an unused
TypeName pool in both interpreter and native JIT. Reproduce in the profile
below with `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
and `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Validation: local C++98 syntax checks and an additional ASan/UBSan
100,000-node graph check passed (leak detection unavailable locally).
[Native CI run 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
passed both specialized TypeName/domain-memory tests and the selected
SWF/AVM2/codecs/worker/channel/mutex regressions on Linux x86-64 and ARM64:
**399 passed, 16 skipped, zero failed out of 415** per architecture.
The verification branch has identical runtime and test source blobs.
[Bundled dependencies 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
also passed Linux/Windows/macOS builds and startup and Android ARM64 compilation;
this is not runtime TypeName or Vector acceptance on those platforms.

## 0.2499 — R04: checked AVM2 domain memory

SWF 10 admits the ten ABC domain-memory instructions `li8/li16/li32/lf32/lf64`
and `si8/si16/si32/sf32/sf64`, with verified operands and the existing shared
interpreter/JIT C entry-point dispatch. [Activation memory operations](../src/avm2/domain_memory_ops.cpp)
coerce operands before resolving the current buffer, then check the full range
before touching it. Integer loads of 8/16 bits are unsigned; 32-bit loads are
signed. Floating access uses IEEE binary32/binary64. All instructions are
little-endian regardless of ByteArray.endian and never move its cursor.

[Domain binding](../src/avm2/domain_memory.cpp) provides ApplicationDomain.domainMemory
and MIN_DOMAIN_MEMORY_LENGTH (1024) for SWF 10. Until assignment, a domain uses
zero-filled private scratch memory; null unbinds the selected ByteArray.
The domain strongly roots the selected buffer; the reverse subscriptions
are weak. Length changes and zlib replacements are checked before publication.
A shared ApplicationDomain shares its buffer within its owner context.
Cross-context worker ByteArray sharing and atomic memory operations remain open.

[Domain-memory test](../tests/avm2_domain_memory.cpp) covers FWS/CWS, all ten
instructions, range/type failures, signedness and IEEE special values,
independent and explicitly shared domains, GC and weak subscriptions.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Native CI run 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
verified Linux x86-64 and ARM64 before publication: 23 exact trace values,
FWS/CWS, 20 admission failures, 7 runtime faults per mode and domain isolation,
with native JIT and zero fallback. The selected SWF/AVM2/codecs/worker/channel/
mutex regressions on each architecture: **398 passed, 16 skipped, zero failed
out of 414**. After building matching test executables, reproduce them with:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

The temporary CI-only branch used the same runtime and test source blobs as
master `85cceeee`. The [bundled-dependencies run 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
also passed Linux, Windows and macOS builds/startup and Android ARM64 compilation.
Windows, macOS and Android runtime tests of the new feature are not established. R04 remains open for Vector, generic types, Dictionary
and remaining AMF3 behavior. No full SWF 10 or later compatibility claim.

## 0.2498 — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) subsequently passed Linux, Windows and macOS builds/startup and Android ARM64 compilation. This is build/startup evidence, not execution of worker tests on all four targets.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
<!-- source-links:end -->

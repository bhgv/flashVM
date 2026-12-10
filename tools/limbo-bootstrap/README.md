[v0.1721 scalar Dis64 producer / скалярный backend](../../disVM/DIS64-SCALAR-COMPILER.md):
explicit `-6`, shared pilot validation, unchanged ordinary Dis; Coco/R remains primary.

[v0.1699 native64 frame/collector import and independent checks](../../disVM/SYNC.md):
source56b8fa4a3285cba8f1ffd2c4ade66d18c12d5d1f,281 selected files. The actual
compiler files retain their prior hashes; this checkpoint does not switch the
bootstrap target or authorize new native calls.

# Temporary source-built native Limbo bootstrap

[Русский](README.ru.md) · [Own compiler priority](../../compiler/limbo/OWN_COMPILER.md) ·
[Update policy](../UPSTREAMS.md)

Source: https://github.com/bhgv/Inferno-OS-bhgv, branch experiment. Exact commit
and imported hashes are in [UPSTREAM.json](UPSTREAM.json). Both limbo/ C sources
and appl/cmd/limbo/ Limbo sources are retained. The latter, including stubs.b and
sbl.b, are reference material for our compiler, not silently presented as our
Coco/R implementation. The primary compiler remains compiler/limbo + FIR.

Why a native tool still exists: our current numeric Limbo→FIR compiler cannot
compile the whole IDE/Coco/R generator yet. This locally built bootstrap closes
that build dependency without a ready-made foreign SDK. It is explicit and
replaceable, not the deployed IDE runtime. Its historical generated yacc parser
is compiled as source; no yacc executable is required. Our new parsers use Coco/R.

```sh
./build-workspace.sh --projects limbo-bootstrap --tests
./build-workspace.sh --projects ide
```

The selected closure includes lib9 formatting/UTF, buffered I/O, numeric conversion,
module interfaces and two MD5 implementation files for Limbo type fingerprints.
The latter is the RSA Data Security, Inc. MD5 Message-Digest Algorithm, with its
original notice retained. There is no external crypto SDK, Keyring service,
graphical implementation, whole Inferno OS or prebuilt executable dependency.
POSIX C/fenv adapters stay outside pristine upstream sources. The ARM-only
return-address inline is replaced at the include boundary by a native compiler
intrinsic; ARM assembly is not built. The bootstrap masks hardware FP traps.
This support is not a full portable Dis host/FPU/scheduler implementation.

## Products and compatibility

The tests compile unsigned Dis XMAGIC bytecode with -g, require .sbl 2.1 and
exercise legacy -a C scaffolds. Full reference flags live in the retained source;
-g emits Dis debug data, -a emits C declarations and -t MODULE emits runtime tables.
For example, after creating build/output:

```sh
build/workspace/limbo-bootstrap/limbo-bootstrap -g -I ide/dis -o build/output/idecore.dis ide/dis/idecore.b
build/workspace/limbo-bootstrap/limbo-bootstrap -a ide/dis/idecore.m > build/output/legacy-ide-declarations.h
```

Successful compilation/header/source-map checks are not VM execution acceptance.
The upstream legacy compiler emits its existing 32-bit Dis data/frame conventions;
new 64-bit JIT leaf support alone does not finish all native frame/layout ports.
A compiler and emulator from different forks must not be assumed ABI-compatible.
IDE execution tests/demo still require an explicitly selected matching EMU_EXECUTABLE;
when using another runtime, provide its matching compiler/header overrides too.

## Direct build with mk, Make or Meson

```sh
./build-workspace.sh --backend mk --projects mk,iyacc,limbo-bootstrap --tests
```

This builds actual native mk and iyacc, regenerates `limbo.y`, compiles native
Limbo with CC/ar, then tests all three products. Neither CMake nor emu is needed.
The same selection works with `--backend make` and `--backend meson`; the latter
requires Meson/Ninja. `bootstrap.sh` uses the explicit `*.sources` lists, mirrors
the standalone CMake archive/link order and writes only into the output tree.
`CC`, `AR`, `CPPFLAGS`, `CFLAGS`, `LDFLAGS` follow the other bundled native tools.
Direct invocation requires an already built matching iyacc and skeleton root:

```sh
IYACC_EXECUTABLE="$PWD/build/workspace/iyacc/iyacc" \
IYACC_ROOT="$PWD/build/workspace/iyacc" \
  bash tools/limbo-bootstrap/bootstrap.sh build/workspace/limbo-bootstrap
```

No runtime modules or whole Inferno installation are imported for this path.


## LP64 big-constant identity fix

The pinned C compiler uses a 32-byte internal name for `big` constants. On LP64,
casting a negative value/high half to `long` can format sixteen digits per half;
truncation then merges different values, for example -2 and -5. Both build routes
now prepare a derived ecom source with explicitly masked 32-bit unsigned halves,
producing a complete fixed 20-character name (21 bytes including NUL). The pinned snapshot stays unchanged.
See [preparation](prepare_ecom.py), [actual compiler-output regression](tests/big_constants.py)
and [upstream patch](patches/0001-bound-big-constant-names-on-lp64.patch).
Python 3 is a build-time source preparation dependency, not a deployed runtime.
The patch applies to the owner repository's `limbo/ecom.c`; its Limbo implementation
already uses `bhex(value,16)`. Native execution tests additionally distinguish
negative seek offsets and offsets above 2 GiB in both JIT/interpreter modes.


## Native dtoa and parser preparation

The Math interface's Infinity/NaN constants exposed LP64 out-of-bounds access in
retained dtoa: its arithmetic limbs and double halves assumed 32-bit long. Both
CMake and direct builds now prepare 32-bit int limbs, validate that width at
compile time and pack signed subtraction halves through unsigned shifts.
[Preparation](prepare_dtoa.py) · [upstream patch](patches/0002-use-32-bit-dtoa-limbs.patch).
The retained source/notice stays unchanged. Actual compiled Dis tests compare 134
binary64 constants with independent bit patterns, including overflow, subnormal,
maximum finite and signed zero, under UBSan as well as the normal runtime.
The shared Python [parser preparation](prepare_parser.py) also gives freshly
regenerated iyacc parsers their real sentinel slot in direct builds.

[Rune provider integration test](tests/rune_providers.c) links the public bounded/allocated wrappers and Fmt builder against the actual selected archive. It checks zero-capacity nonmutation, Unicode scalar truncation, multi-growth cursor retention and caller-owned flush/free. / Проверка публичных Rune-функций связывается с настоящим архивом библиотеки: нулевая ёмкость, обрезка по рунам, рост буфера и сохранение владения после flush.

The current pinned Inferno parser already reserves and checks its sentinel, recovery
pops and empty reductions. `prepare_parser.py` preserves those guards and applies
a bounded 1024-slot host capacity after the upstream header, which otherwise
sets 200. Historical source anchors remain checked; this does not change the
primary Coco/R compiler or the upstream snapshot.

## Shared operand writer

The current selected source includes include/dis-operand.h with limbo/dis.c.
Both streaming and buffered writers use its checked signed30 encoding, with
unsigned shifts and no partial write on range/capacity failure. The registered
dis-constants test exercises both production writers and fixed-word output.
This preserves classic wire bytes; it does not enable the proposed Dis64 ABI.


The POSIX support library also supplies decimal conversion to native DisVM.
Its owned `host/decimal_sync.c` facade protects Gay dtoa/strtod/freedtoa caches
with one native mutex; returned digit buffers remain caller-owned until freedtoa.
`prepare_dtoa.py` renames only the private entry points in the build view and
preserves imported sources. With BUILD_TESTING, `limbo_bootstrap_decimal_threads`
checks real concurrent parsing, exact binary64 round-trips and digit ownership.

Native lib9 formatter publication and lookup share a short metadata mutex;
callbacks run after unlock and may format recursively. The build-owned
`prepare_fmt.py` adaptation and `host/format_sync.c` leave imported source intact.
`prepare_errstr.py` keeps native custom-error bytes in OS-thread TLS alongside
errno. The format/error thread tests cover cold registration, callback reentry,
private output, custom error text and ordinary OS error fallback.

## Embedded compiler state

The DisVM build uses a partial link to place the retained compiler's writable
globals in the range saved for each VFS compilation. The linker allocates
tentative definitions in `COMMON` at this step, including with older GCC
defaults. Minimal line tables in the embedded compiler make native crash
reports identify source lines in the compiler itself.
[Embedded build](host/EmbeddedCompiler.cmake)

## Styx export types

The hosted eight-byte target retains [resolved call types, field names and the public module declaration](STYX-TYPE-TABLE.md) in ordinary Dis images.

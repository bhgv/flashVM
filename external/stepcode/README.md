# Optional STEP exchange sources

[Русский](README.ru.md) · [ModelIO / CAD plan](../../common/modelio/doc/ARCHITECTURE.md) · [Shared dependencies](../README.md)

STEPcode is the schema-driven STEP exchange library (formerly NIST SCL).
It reads/writes Part 21 data and resolves entity references using an EXPRESS
schema; it is not a geometric modeling kernel or graphics provider. We use its
native late-bound C++11 representation, which retains entity types, values,
references and topology without requiring generated C++ classes per entity.

**Upstream:** [stepcode/stepcode](https://github.com/stepcode/stepcode/tree/24783b448511b8f6bce2829286a3f00015430236),
pinned at 24783b448511b8f6bce2829286a3f00015430236.
The upstream build declares 0.8.1 and CMake 3.12. We supply a separate tested
CMake 3.10 recipe using static C11/C++11 targets. Preserve the [BSD-3-Clause
license](upstream/COPYING), [authors](upstream/AUTHORS),
[licensing intent](upstream/INTENT.md) and original notices in the schema files.
[Exact source inventory](UPSTREAM.txt) records SHA-256 hashes. No upstream
source modifications, LFS, Git submodules or build-time downloads.

## Selection and size

Uncompressed tracked-file bytes (decimal MB) at the pinned revision:

| Set | Files | MB |
| --- | ---: | ---: |
| Whole upstream repository (without Git store) | 695 | 35.858 |
| Upstream data directory (schemas plus example STEP models) | 74 | 28.944 |
| Selected EXPRESS schemas: AP203, AP203 ed.2, AP214 ed.3, AP242 MIM | 4 | 4.264 |
| Selected runtime, parser/generator sources, headers, licenses, grammar | 318 | 2.519 |
| **Total directly included upstream files** | **322** | **6.783** |

Runtime source groups: clutils, cldai, clstepcore and cleditor (including the
Part 21 reader/writer). Native build-time tools: EXPRESS parser, its retained
printable generated C/H lexer/parser and original grammar, exppp and exp2cxx.
Only four EXPRESS schemas are carried; sample STEP models, other schemas,
test suites, Python generator/bindings, separate lazy reader and its Judy code,
documentation bundles and prebuilt tools are omitted. No CAD kernel (including
OCCT/Open CASCADE), viewer or graphics library is a dependency.

## Build with CMake 3.10

From the repository root, using a local C11/C++11 toolchain:

```sh
mkdir -p build/stepcode
(cd build/stepcode && cmake -DCMAKE_BUILD_TYPE=Release ../../external/stepcode)
cmake --build build/stepcode --target fvm_stepcode_checks
(cd build/stepcode && ctest --output-on-failure)
```

With the regular FlashVM component CMake, configure using
`-DFVM_BUILD_STEPCODE=ON` (defaults OFF), build the same
`fvm_stepcode_checks` target, run CTest in its `bundled/stepcode` build
subdirectory. The C++11 requirement remains isolated, not a new requirement
for C-only DisVM or the C89/C++98 FlashVM core. This is not yet a VM linkage
or a guest-facing ModelIO importer.

| Option / target | Purpose |
| --- | --- |
| `FVM_STEPCODE_SCHEMAS` | Semicolon-separated profiles: ap203;ap203e2;ap214;ap242 (default all four). E.g. `-DFVM_STEPCODE_SCHEMAS=ap242`. |
| `FVM_STEPCODE_METADATA` | structural (default conversion profile); full retains additional generated rule/function/schema text metadata. Neither is proof of exhaustive EXPRESS constraint evaluation. |
| `FVM_STEPCODE_TESTS` | ON by default; OFF excludes the native checks. |
| `fvm_stepcode_profiles` | Build all selected static libraries without tests. |
| `fvm_stepcode_checks` | Build libraries and native roundtrip/link checks. |
| `fvm_stepcode_exp2cxx` | Native generator, built from retained source. |
| `fvm_stepcode_runtime` | Part 21 exchange core independent of the generator. |
| `fvm_stepcode` | CMake interface target linking all selected profile libraries and exchange core. |
| `fvm_stepcode_ap203`, etc. | Link only the needed schema and runtime. |

The only build-time executable is the locally built C/C++ exp2cxx generator.
It produces the schema C++ files under the build directory (never in Git).
Use the system C/C++ standard libraries; Windows additionally uses the
system shlwapi interface. No installed STEP SDK, Python, Lemon, Perplex, re2c,
OCCT, Qt or other CAD/graphics libraries are needed for this recipe.

For a real cross build, first build a native host generator from the same
source revision with `-DFVM_STEPCODE_HOST_TOOLS_ONLY=ON` in a separate
native build tree, then pass the absolute path to the executable as
`-DFVM_STEPCODE_HOST_EXP2CXX=/path/to/fvm_stepcode_exp2cxx` in the
target configuration. It is an output from the common CMake source build,
not an externally supplied binary. The target generator is not executed;
schema descriptors are generated locally on the host. Target platform
compiler/SDK and actual device validation are separate requirements.

## Native usage and limitations

Include [profile declarations](include/fvm_stepcode/profiles.hpp) and
the upstream [Registry](upstream/include/clstepcore/Registry.h),
[STEPfile](upstream/include/cleditor/STEPfile.h) and
[InstMgr](upstream/include/clstepcore/instmgr.h) headers. Link the selected
CMake schema target (or aggregate). A calling program selects a profile
matching its file's FILE_SCHEMA. Create the Registry with its initializer,
then InstMgr and a strict STEPfile; read using ReadExchangeFile and inspect
all status, error and warning values. Verify instances before
WriteExchangeFile. The [roundtrip example/test](tests/roundtrip.cpp)
shows the actual calls and compares every canonical data-section record.

The test fixtures are original source text in the test, created only in the
build directory. The four schema profiles preserve a cylindrical surface
(radius and placement) and four-face tetrahedron B-rep across read/write;
a fifth check links all four and initializes their registries sequentially.
Linux x64 with GCC 14.2 and actual CMake 3.10.3: 5/5 standalone, 5/5 main
FlashVM entry point. The full AP242 option and explicit native-host-generator
path also pass two tests in a simulated cross configuration using the same
architecture; that is not Windows, Android or arm64 validation.

STEPcode's current reader reopens the host filesystem input on its second
pass and has global descriptor/header state and diagnostic output. It is
currently a **trusted native-file** codec, not a safe arbitrary guest-byte
API. No concurrent access, untrusted parser admission, exhaustive Part 21
edition/EXPRESS compliance or CAD operations are claimed. Further work:
controlled memory/host-stream input, explicit resource limits, schema
selection and loss/error handling, then C ABI / ModelIO scene/CAD integration,
geometry/tessellation and an AS3 viewer. OCCT is deferred; see the linked
architecture note.

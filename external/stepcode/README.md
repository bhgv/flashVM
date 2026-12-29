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

With FlashVM, STEPcode is enabled by default (`-DFVM_BUILD_STEPCODE=ON`),
including all four profiles and the host [ModelIO C ABI](../../common/modelio/README.md).
`-DFVM_BUILD_STEPCODE=OFF` excludes the native codec. The C++11 requirement
remains isolated: the FlashVM core is C89/C++98 and the standalone C ModelIO
and DisVM core do not require C++.

| Option / target | Purpose |
| --- | --- |
| `FVM_BUILD_STEPCODE` | ON in FlashVM; OFF excludes the native codec and generator. |
| `FVM_BUILD_MODELIO` | ON in FlashVM; OFF omits the ModelIO C facade and STL, independently of STEPcode. |
| `FVM_STEPCODE_SCHEMAS` | Semicolon-separated profiles: ap203;ap203e2;ap214;ap242 (all four by default); e.g. `-DFVM_STEPCODE_SCHEMAS=ap242`. |
| `FVM_STEPCODE_METADATA` | structural (default exchange); full adds generated rule/function/schema text metadata; not exhaustive EXPRESS evaluation. |
| `FVM_STEPCODE_C_IMAGES` | ON: generated relocation-free schema and complex topology tables are C99; OFF: retain the original C++ table output. |
| `FVM_STEPCODE_TESTS` | ON in standalone builds, follows `FVM_BUILD_TESTS` by default inside FlashVM. |
| `fvm_stepcode_profiles` | Build all selected static libraries without tests. |
| `fvm_stepcode_checks` | Build native roundtrip/link checks. Run CTest in `bundled/stepcode` when using FlashVM. |
| `fvm_stepcode_exp2cxx` | Native generator, built from retained source. |
| `fvm_stepcode_runtime` | Part 21 exchange core independent of the generator. |
| `fvm_stepcode` | CMake interface target linking all selected profile libraries and exchange core. |
| `fvm_stepcode_ap203`, etc. | Link only the needed schema and runtime. |

### C code generation

STEPcode's late-bound API v2 already emits fixed-width, offset-based tables.
[SplitCImages.cmake](SplitCImages.cmake) derives a C layout header from the
pinned record and enum declarations, moves schema and complex-entity data
into `generatedSchemaImage.c` and `generatedComplexImage.c`, and retains
small C++ binding files. Both ABI layouts originate from the same declarations;
normal image runtime validation still runs. This is a C output stage of the
schema generator, not a C port of the STEPcode runtime. C++11 remains needed
for registry, entity operations and the native generator itself. The original
upstream files are unchanged. Generated C/C++ and executables exist only in
build directories, never in Git. Neither Python nor a system STEP SDK is needed.

<a id="portable-names"></a>
### Portable STEPcode complex names

In [Windows CI](https://github.com/bhgv/flashVM/actions/runs/52558626597/job/162619642666) the compressed entity name pool exceeded the MSVC string literal limit in AP203e2, AP214 and AP242 (C2026). [ComplexNames.cmake](ComplexNames.cmake) converts the identifier pool into character constants before C99 compilation. The optional MSVC C++ path builds a separate converted copy. The original exp2cxx output and the pinned dependency stay intact.

The script accepts the pinned ASCII identifier alphabet and octal NUL separators. It checks the array capacity including the implicit final terminator. Any unknown escape or length mismatch stops generation. [The regression](tests/complex_names.cmake) compares an 81,922-byte synthetic pool with the expected initializer. Run `ctest -R fvm_stepcode_ --output-on-failure` in a native test build to include the four exchange round trips and joint registration test.

On Linux x86-64, GCC compiled all four complex images in both metadata modes with overlength strings treated as errors. Each C and converted C++ image matched every byte of its original C++ object. The largest AP242 image was 157,888 bytes including a 59,835-byte name array. The [Windows 2022 build and startup check](https://github.com/bhgv/flashVM/actions/runs/52562720702/job/162633894483) passed for 0.2860.

### Cross compilation

When CMake is cross-compiling, [HostGenerator.cmake](HostGenerator.cmake)
uses ExternalProject to configure a separate **native** build of the included
exp2cxx sources automatically, without propagating the target toolchain or
sysroot. The resulting program is used to generate target C data and C++
bindings. Override the host compiler/build system with
`FVM_STEPCODE_HOST_CC`, `FVM_STEPCODE_HOST_CXX` and
`FVM_STEPCODE_HOST_GENERATOR` if needed. Host flags are separately set through
`FVM_STEPCODE_HOST_C_FLAGS`, `FVM_STEPCODE_HOST_CXX_FLAGS`, `FVM_STEPCODE_HOST_LINK_FLAGS`. Alternatively build the generator
with `-DFVM_STEPCODE_HOST_TOOLS_ONLY=ON` and pass its absolute path via
`FVM_STEPCODE_HOST_EXP2CXX`; use the same pinned source revision. No build-time
network download. Actual target SDK/compilers and platform validation remain separate.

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

The upstream native pathname reader reopens the file for its second pass.
The [ModelIO memory adapter](../../common/modelio/doc/modelio_step_transcode.md)
uses the protected header and DATA routines with the same borrowed input
snapshot, strictly preflights a single HEADER/DATA section, profile, IDs and
limits, and serializes access to its registry. Direct STEPcode access is not
covered by that lock. This remains a **trusted-host** exchange codec, not a
sandbox for untrusted guest data; full EXPRESS constraints, geometric editing,
units/assembly semantics, tessellation and ActionScript/DisVM bindings are open.

# VM-independent compiler service library

[Русский](README.ru.md)

[Contract EN](../../ide/COMPILER-SERVICE.md) / [RU](../../ide/COMPILER-SERVICE.ru.md) · [Public C99 API](compiler_engine.h) · [Actual API fixture](test_engine.c)

This library composes our existing source/FIR and SWL libraries. It owns staging
and returns complete copied artifacts/debug bytes. It includes no VM headers,
spawns no CLI process and grants no UI or document authority. The corresponding
optional native module is Fircompiler; Limbo idecompiler owns workspace jobs.

Build independently with the four explicit matching FIR/SWL include/library
paths documented in the contract. Enable DVM_COMPILER_TESTS for real compilation,
source/backend/options/budget failures, recovery, double disposal and unavailable
staging. The service is serialized and blocking; source parsers are Coco/R.
The numeric source profile accepts up to 64 KiB and each AS3 source compiled
to ABC can hold up to 2 MiB. Artifacts and debug results each have a separate
2 MiB budget.
The supported dependency layout currently uses POSIX static .a archives.
The standalone build finds the checked-in zlib built by SWL as
`libfvm_zlib.a` beside `libswl_core.a`. The integrated runtime shares its
already-built zlib target with the compiler.

Do not save, execute or relabel an output unless stage is DVM_COMPILE_OK. Dispose
any previous result before reusing its storage; input stays caller-owned.
Both returned buffers are native-owned copies and must not be installed as a
shared Dis/FlashVM heap object. The native binding copies them into mapped roots.

For a standalone AS3 script or document class, target 7 produces CWS 9 with
an empty debug buffer. The [project API](dvm_compile_as3_project.md) accepts
imported source snapshots.
The backend emits verified ABC and passes it to SWL. The source and artifact
budgets apply. [FIR ABC](../../fir/v1/doc/fir_abc_module.md)

## Canonical binary layout (0.1.1)

Binary backends now consume reparsed canonical FIR, matching separate CLI stages.
Constant folding can remove temporary instructions while leaving original
in-memory value slots allocated; reparse gives the same slot layout to library
and CLI consumers. Original FIRDBG1 stays separate. The standalone canonical
regression compares exact Dis bytes for four languages and both options, and
export acceptance compares all three formats with independently run tools.

[Exact SWF9–43 output and FWS/CWS/ZWS](dvm_compile_as3_project_ex.md).

[Native Limbo call and IDE worker](../../ide/dis/examples/as3-target/README.md).

[Shared native-name profile gates](dvm_as3_native_profile_minimum.md): exact target declaration checking.

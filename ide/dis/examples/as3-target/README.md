# Exact SWF target in Limbo and the Dis IDE

[Русский](README.ru.md) · [Fircompiler interface](../../../../disVM/module/fircompiler.m) · [IDE compiler service](../../../COMPILER-SERVICE.md) · [C99 API](../../../../disVM/compiler/dvm_compile_as3_project_ex.md)

The [example](main.b) builds one document and its two-frame SWLP1 variant.
Both use our Coco/R/FIR compiler. The dependency is found in a mounted
source archive through **the caller's Dis VFS** or passed as an editor snapshot.
The two paths must give byte-identical output and selected source index.

## Choose a target

A Limbo application with the optional native compiler loads:
```limbo
native := load Fircompiler Fircompiler->PATH;
if (native == nil) {
    raise "compiler unavailable";
}
if (native->targetavailable(13, Fircompiler->Zws)) {
    (stage, movie, sources, message, nil, nil, nil, nil, nil, nil) :=
        native->compileprojecttarget(1, Fircompiler->ListSources, 13,
            Fircompiler->Zws, body, path, inputs);
    # Examine stage before consuming movie/sources. / Проверить stage.
}
```

Here `body` is the frozen source byte array, `path` the logical source
name, and `inputs` the array of named byte snapshots. The same API accepts
debug=1 for unoptimized debug, debug=2 for authored scene debug and debug=3
for the selected path index. Debug=0 is the release build without source index.
The old compileproject method still chooses SWF9 or SWF10 automatically and CWS.

The revision-bound worker uses the existing Request layout:
`compiler->as3target(13, Fircompiler->Zws, Fircompiler->ListSources)`
returns a target cell for an AS3 Build. A malformed tuple returns -1.
The workspace still admits completed artifacts by exact ticket and revision.
No filename extension or container relabeling is used to infer a version.

## Build and run

Prepare the matching SDKs with CMake 3.10, as described in the
[C99 service](../../../../disVM/compiler/README.md).
Configure disVM/runtime with DVM_RUNTIME_COMPILER=ON and the four explicit
DVM_COMPILER_FIR/SWL_INCLUDE/LIB paths. The ordinary disvm target builds
the Limbo module and matching native runtime. Build flashvm_tests_avm2_zws
with FlashVM JIT/image codecs as in the
[compiler example](../../../../disVM/compiler/examples/as3-target/README.md).
From the checkout (adjust build paths):

```sh
python3 disVM/runtime/test_as3_target.py --runtime build/disvm/disvm --runner build/vm/flashvm_tests_avm2_zws --zws ON
```

Use --zws OFF with a runtime linked to the SWL SDK built without ZWS.
The script generates a temporary archive, uses both Dis dispatch modes,
tests invalid native-cell values, saved artifacts, old behavior and
all exact target/encoding combinations, then plays the SWF13–26 output in
both FlashVM engines for SDK ON. It creates no tracked binary files.
The SWF version is a container choice, not a promise that all native
classes and members of that Player version are available. The graphical
version selector and versioned API catalogue are separate work.

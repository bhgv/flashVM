# Tutorial: typed data and a shared AMF3 graph

This example converts integer samples into a numeric vector, stores two references to it in a Dictionary and copies the graph through ByteArray. It shows why copying a graph preserves internal aliases while leaving the source independent.

## Steps

1. Push 3, 1, 2 into a growable Vector of int and sort numerically.
2. Convert to Vector of Number and store 1.25 in index zero. The original integers stay unchanged.
3. Create a strong Dictionary, storing the same numeric vector at keys first and alias.
4. Write the graph to a fresh ByteArray with default encoding 3, reset position and decode it. Check the returned type before reading.
5. Update the restored vector at index 1. Both restored references observe 7.5; the original observes 2.

ByteArray owns its managed storage; Dictionary and Vector references remain in the VM context. Garbage collection handles them when unreachable. Serialization is synchronous, potentially budget-limited and may throw for unsupported or malformed graphs. No SOL, network, cross-thread sharing or arbitrary class aliases are used.

[Русский](README.ru.md) · [Source](TypedDataTutorial.as) · [Guide](../../../doc/AVM2_SWF10_CONTAINERS.md)

## Build and run

From the repository root, with CMake, Ninja, a C/C++ toolchain, Java, Python 3 and Git. The pinned checkout supplies compiler and compile-time API declarations. The runner wraps generated ABC in SWF 10 and loads it in FlashVM.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_typed_data/TypedDataTutorial.as
```

The runner compares expected traces in both engines with ASC optimization on and off. Native JIT is verified where available. Temporary compiler files are cleaned up automatically.

## Expected output in each mode

```text
typed 1,2,3 1.25,2,3
graph true true
alias 7.5 2
```

## API and implementation

| API | Use in this program |
|---|---|
| Vector constructor, push | Allocate typed managed storage and append three values; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#vector). |
| sort(Array.NUMERIC) | In-place numeric ordering; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#vector). |
| Vector conversion, [] read/write, join | Copy and convert values, checked index access and text formatting; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#vector). |
| Dictionary constructor, [] read/write | Retain shared references under string keys; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#dictionary). |
| ByteArray constructor, writeObject | Allocate and serialize graph preserving aliases; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#amf3). |
| position, readObject | Set cursor and read a new graph in the VM; [contract](../../../doc/AVM2_SWF10_CONTAINERS.md#amf3). |
| as, ===, !==, trace | Checked reference type, identity and trace to host; [conversion/reflection](../../../src/avm2/types.cpp), [handlers](../../../src/avm2/handlers.cpp). |

# AS3 tutorial: Load an approved file into ByteArray

[Русский](README.ru.md) · [Source](FileReferenceLoadTutorial.as) · [API guide](../../../doc/AVM2_SWF10_FILE_LOAD.md)

## Build and run

This standalone document is exercised by a deterministic host: it supplies `sample.bin`, containing four bytes `41 00 42 FF` (hexadecimal). No file on the user's computer is opened. Use a configured player-images build and the pinned ASC import declarations described by the [fixture runner](../../../tests/fixtures/avm2/swf10/run_asc_trace.py). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_player9_host
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_player9_host \
  flashVM/examples/actionscript/swf10_file_load/FileReferenceLoadTutorial.as
```

The host runs the generated SWF in both execution modes and with both host capability settings. Both ASC optimization variants are compiled. The new host tests a real native JIT entry count rather than relying on the selected execution-mode label.

## Step by step

1. The MovieClip constructor creates a FileReference and verifies that `data` and `load()` exist, without reading data. Reading it before successful load, and loading before selection, each raises error 2037. This demonstrates that constructing FileReference does not grant filesystem access.
2. Install SELECT, OPEN, PROGRESS and COMPLETE listeners before `browse()`. The C host accepts that request, pins the receiver and later supplies a selection token and basename. In an interactive application, start the chooser from a mouse/key handler instead of the constructor; add I/O and security error listeners.
3. The SELECT listener reads the copied metadata and calls `load()`. While the request is pending, `data` is still unavailable and another load raises 2174. With a legacy host that has not opted in, load raises IOError 2038 and no LOAD request reaches the host.
4. The owner thread delivers OPEN and PROGRESS. The test deliberately attempts inconsistent progress, a short buffer, a null nonempty buffer and a byte-less COMPLETED event; none may publish bytes. It calls the [byte completion C API](../../../doc/FVM_AVM2_FILE_LOAD_COMPLETE.md) with exactly four bytes. COMPLETE sees length 4, position 0, and reads all four bytes, including zero and 255. Assignment to `data` fails with 1074, but resetting ByteArray.position is legal. The same buffer identity is returned by subsequent reads.
5. The host collects garbage before advancing the next frame. The only remaining ByteArray reference is in FileReference. The exit-frame listener reads the retained bytes, keeps a separate local reference, starts another load and cancels it. Reading `file.data` now fails, while the independent buffer remains valid. The host checks that late responses to both completed and cancelled serials are fenced. Finally, the script removes listeners and the host releases the receiver pin.

Match the complete output against [the trace](FileReferenceLoadTutorial.trace.txt). Important lines include `complete true 4 0 65 0 66 255`, `retained 4 65` and `cancelled data 2037`. Do not reuse the received bytes as trusted strings without validating length/format. This tutorial intentionally uses an embedding host test. For a real chooser see the separate [native GTK tutorial](../swf10_native_file_load/README.md).

## References

- [FileReference.load](../../../doc/AVM2_FILE_REFERENCE_LOAD.md) and [FileReference.data](../../../doc/AVM2_FILE_REFERENCE_DATA.md) — operation and buffer lifetime.
- [Host capability](../../../doc/FVM_AVM1_SET_FILE_HOST_EX.md), [completion](../../../doc/FVM_AVM2_FILE_LOAD_COMPLETE.md) and [test host source](../../../tests/avm2_file_load.inc) — asynchronous C ABI.
- [Events](../../../doc/AVM2_SCENES_EVENTS.md), [ByteArray](../../../src/avm2/byte_array.cpp), [legacy chooser](../../../doc/AVM1_HOST_SERVICES.md).

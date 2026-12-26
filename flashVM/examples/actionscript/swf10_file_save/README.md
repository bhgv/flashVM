# AS3 tutorial: Save a snapshot with an explicit file service

[Русский](README.ru.md) · [Source](FileReferenceSaveTutorial.as) · [Reference](../../../doc/AVM2_FILE_REFERENCE_SAVE.md)

## Build and run

The deterministic C host receives data in memory and simulates an approved destination. It does not modify user files. Use the player-images profile and pinned ASC declarations from the [fixture runner](../../../tests/fixtures/avm2/swf10/run_asc_trace.py).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_file_save
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_file_save \
  flashVM/examples/actionscript/swf10_file_save/FileReferenceSaveTutorial.as
```

## Walkthrough

1. Install SELECT, OPEN, PROGRESS and COMPLETE listeners before `save()`. Fill ByteArray with four bytes including NUL and FF; set the cursor to 2. The host receives all four bytes and the cursor remains 2. Editing the original after return cannot change the snapshot.
2. A second request before completion receives error 2174. The host explicitly opts in through [fvm_avm1_set_file_host_ex](../../../doc/FVM_AVM1_SET_FILE_HOST_EX.md) with FILE_CAP_SAVE, then copies the [borrowed bytes](../../../doc/FVM_AVM2_FILE_SAVE_VIEW.md). It delivers events later on the owner thread; an old host receives no SAVE request.
3. COMPLETE starts a UTF-8 save, after showing that a name containing a path is rejected. The host checks all four UTF-8 bytes including NUL and the Cyrillic letter. The next completion saves XML markup; the host checks its exact nine bytes.
4. The final empty snapshot is accepted and immediately cancelled. The host rejects late cancellation events, checks wrong serials, early OPEN, inconsistent SELECT, premature progress and short completion. GC runs between replies; the host pins and unpins the receiver.
5. Compare [the expected trace](FileReferenceSaveTutorial.trace.txt). In an interactive application initiate save from a user action, handle I/O/security/cancel, and implement actual approved writing on the host. The test only checks the portable C API and script semantics; no native chooser or real disk is tested.

The same [native host test](../../../tests/avm2_file_save.cpp) runs the interpreter and native JIT and checks that no interpreter fallback occurs in JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../../../include/flashvm/avm1_file_reference.h#L107) |
<!-- source-links:end -->

# Shared native-name catalogue gates

[Русский](dvm_as3_native_profile_minimum.ru.md) · [C99 header](compiler_engine.h) · [Exact project target](dvm_compile_as3_project_ex.md) · [AVM2 runtime profiles](../../flashVM/doc/AVM2_API_PROFILE.md)

`dvm_as3_native_profile_minimum(name)` returns the recorded minimum
profile of an exact canonical dotted name, e.g. 1100 for flash.display.Stage3D.
It returns zero for null or a name absent from the table. Zero is not evidence
of support in Player 9, or in this compiler.

The [common source table](../../common/as3profile/native_names.inc) records 129
existing native IDs and their minimum name profile. The exact SWF target
compiler uses the same [AUTO and ceiling table](../../common/as3profile/swf_levels.inc)
as the runtime. SWF 10 AUTO means FP10.0, not 10.1.

| SWF | AUTO profile | Maximum requested runtime profile |
| --- | --- | --- |
| 9 | 900 | 900 |
| 10 | 1000 | 1001 |
| 11 | 1002 | 1002 |
| 12 | 1003 | 1003 |
| 13 | 1100 | 1100 |
| 14 | 1101 | 1101 |
| 15 | 1102 | 1102 |
| 16 | 1103 | 1103 |
| 17 | 1104 | 1104 |
| 18 | 1105 | 1105 |
| 19 | 1106 | 1106 |
| 20 | 1107 | 1107 |
| 21 | 1108 | 1108 |
| 22 | 1109 | 1109 |
| 23 | 1200 | 1200 |
| 24 | 1300 | 1300 |

The new exact target entries check parsed imports, referenced types and
hierarchy of each selected source before resolving its dependencies.
A known name beyond the target receives a source diagnostic with its
original position and no artifact or debug buffer. Unselected editor files
are not checked. Legacy entry points retain their previous behavior.

```c
unsigned first = dvm_as3_native_profile_minimum("flash.display.Stage3D");
/* 1100: name gate, not hardware availability or member support. */
```

[Source test](test_as3_target.c) exercises negative declarations at each
version boundary and unknown/package-distinct names. The native runtime
equivalence test, `flashvm_tests_avm2_api_profiles --catalog`, compares
the old and common gates for all current native IDs. Its usual ASC
fixtures separately test real AVM2 interpreter and JIT name resolution.

This is not a full native member or opcode version catalogue and does
not add newer constructors to the scalar source frontend. Binary SWC/ABC,
dynamic reflection, generic type emission and granular members require
their own validation. Existing runtime checks remain authoritative.

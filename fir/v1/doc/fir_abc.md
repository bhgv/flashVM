# fir_abc

[Русский](fir_abc.ru.md) · [fir1 abc](fir1_abc.md) · [FIR overview](../README.md)

Compile one verified scalar FIR module into an AVM2 ABC 46.16 script.
Use it to embed the backend or build a SWF 9 with the SWL packager.

```c
#include "fir_abc.h"
int fir_abc(FILE *output, FirModule *module, char *error, size_t capacity);
```

| Parameter | Contract |
| --- | --- |
| `output` | Open writable binary stream at the desired insertion point. The caller closes it. |
| `module` | Parsed FIR module. Verification may fill derived metadata. The caller keeps ownership. |
| `error` | Optional mutable diagnostic buffer. |
| `capacity` | Diagnostic capacity in bytes, including the terminator. Zero suppresses writing. |

The function returns 1 for a successful write and 0 for invalid FIR,
unsupported operations, resource limits or I/O errors. It assembles the
whole ABC before writing bytes. A stream error can leave a partial write.
Call synchronously with a private module and stream. The function neither
runs the script nor retains caller data.

FIR 0.75 supports one top-level script with scalar values, local cells,
arithmetic, bitwise operations, comparisons, branches, string concatenation and
`trace`. The AS3 scalar frontend emits masked shifts and ordered Number
comparisons. Limbo uses separate checked shifts.
Classes, callable declarations, external imports and debug maps are outside
this profile. Link against `fir1_ir`.

[Implementation](../compiler/abc_program.c) · [Command example](fir1_abc.md) · [SWF packager API](../../../linker/swl_link_abc_movie.md)

# fir_source_abc_module

[Русский](fir_source_abc_module.ru.md) · [Declaration](../include/fir_abc_project.h) · [Project tutorial](../../../ide/COMPILER-SERVICE.md#as3-projects)

Use `fir_source_abc_module(input, output, unit, error, capacity, diagnostic)`
from `fir_abc_project.h` with `fir1_source_api` and `fir1_io` to translate one
AS3 unit into marked textual FIR. `input` and `output` are caller-owned
streams. `unit` is required writable declaration storage. `error` and
`capacity` describe an optional message buffer. `diagnostic` optionally
receives the first source error and its UTF-8 byte range.

Returns 1 on success. A rejected source writes no FIR and retains a parsed
export name for locating an erroneous dependency. An output I/O failure
may leave a prefix. Serialize calls with the other FIR source entries.

See the [link checks](fir_abc_check_links.md) before publishing a movie.
For declared instance members use [fir_source_abc_class](fir_source_abc_class.md).

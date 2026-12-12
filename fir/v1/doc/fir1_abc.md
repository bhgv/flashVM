# fir1 abc

[Русский](fir1_abc.ru.md) · [FIR API](fir_abc.md)

`fir1 abc INPUT OUTPUT` reads a text FIR file and writes binary ABC 46.16.
The paths must differ. The command verifies INPUT and stages the complete
ABC before opening OUTPUT. Exit status 0 means success, 1 means a
compilation or write error, and 2 means invalid arguments or failure to
open the input or staging stream. Diagnostics go to stderr.

Run this example from the repository root with FIR 0.74 and SWL 0.3.20
on PATH. The first command checks and compiles the scalar sample. The
second wraps it as compressed SWF 9. The source and expected output are
available in the repository. Opening the movie prints 36 and 42.

```sh
fir1 abc fir/v1/examples/as3/variables.fir sample.abc
swl abc sample.swf sample.abc
```

The files are build products and can be removed after the run. The same
backend is available from the host driver via `--swf9` and from DisVM via
the native compiler service. [Sample and trace](../examples/as3/README.md) · [Packager](../../../linker/swl_abc.md) · [DisVM compiler](../../../ide/COMPILER-SERVICE.md)

FIR 0.76 supports brace-delimited `if`, `else`, `while`, `break` and
`continue` in the scalar AS3 source profile. Declare scalar Number bindings
at script level. Conditions use AS3 truthiness and loops keep updates in
typed locals. The [debug compiler entry](../include/fir_abc.h) lowers markers
from the source compiler to ABC `debugfile` and `debugline`. Dis IDE Debug
uses that entry. [Control flow fixture](../../../flashVM/tests/fixtures/avm2/scalar/control.as)

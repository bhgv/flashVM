# swl_link_nc64

[Русский](swl_link_nc64.ru.md) · [NC64 FIR](../../fir/v1/doc/NC64_LINK.md) ·
[Header](../include/nc64_link.h) · [Implementation](link.c)

`swl_link_nc64` resolves local code addresses and links one machine-level FIR
module into a native-cell Dis image.

```c
#include "nc64_link.h"

int swl_link_nc64(const struct FirNc64Module *module, SwlWriter writer,
                  void *context, char *error, size_t capacity);
```

| Parameter | Contract |
| --- | --- |
| `module` | Complete FIR module. Code labels cover the range `0 .. code_count - 1`. The label `code_count` denotes the exclusive end of the code section. |
| `writer` | Required callback receiving the complete image as a pointer and a byte count. Return nonzero on success. |
| `context` | Opaque argument forwarded to `writer`. It may be null. |
| `error` | Optional storage for a NUL-terminated diagnostic on failure. |
| `capacity` | Capacity of `error` in bytes. Zero disables diagnostic output. |

The caller retains the module and keeps it immutable for the call. The image
bytes belong to the linker and are valid during the callback. The function
returns 1 after the writer succeeds or 0 if labels, operands, allocation or
writing fail. Validation and allocation errors occur before the callback.
The linker opens no file, owns no persistent state and completes synchronously.
Independent calls can run concurrently with immutable inputs and independent writers.

Build the C99 library with the explicit FIR source SDK and run its example.

```sh
cmake -S linker/nc64 -B build/linker-nc64 \
  -DFIR_NC64_ROOT="$PWD/fir/v1/nc64" -DBUILD_TESTING=ON
cmake --build build/linker-nc64
ctest --test-dir build/linker-nc64 --output-on-failure
```

The [test](test_link.c) constructs a module with labels out of numeric order,
checks the instruction and data relocations, and rejects a duplicate label.

# swl_link_abc_movie

[Русский](swl_link_abc_movie.ru.md) · [SWL](README.md) ·
[C declaration](include/swl.h#L104) · [Implementation](src/abc_movie.c#L41)

Use the C99 library `swl_core` to package compiled ABC 46.16 into a one-frame
SWF 9 in memory. Load the resulting FWS or CWS in an AVM2 player. Available
since SWL 0.3.19.

```c
#include "swl.h"

int swl_link_abc_movie(const SwlOptions *options, const SwlAbcBlock *blocks,
    size_t count, const char *document_class, int compressed, SwlWriter writer,
    void *user, char *error, size_t capacity);
```

| Argument | Meaning |
| --- | --- |
| `options` | Stage width and height in pixels, 1–3276 each, and integer rate, 1–255 fps. NULL selects 550×400 at 12 fps. The AVM1 extension flag is unused. |
| `blocks`, `count` | Borrowed array of 1–4096 blocks, in output order. Each block contains a byte pointer, its counted length, a UTF-8 diagnostic name (NULL for empty), and a lazy flag of 0 or 1. A lazy script initializes on demand. |
| `document_class` | Optional qualified name such as `demo.TextMovie`. The string is NUL-terminated UTF-8 and binds character ID 0. Use NULL to omit the binding. |
| `compressed` | 0 for FWS. 1 for CWS with zlib compression. |
| `writer`, `user` | Callback and opaque argument. The callback receives a complete movie once and returns nonzero after consuming its bytes. It must copy bytes it needs after return. |
| `error`, `capacity` | Optional diagnostic buffer and its size in bytes. Use NULL and 0 to omit text. |

Returns 1 on success. Returns 0 for invalid arguments, wrong ABC header
version, a size or allocation failure, compression failure or writer failure.
Link failures pass no bytes to the writer. A failed writer may have consumed
some output. The uncompressed movie limit is 64 MiB. The caller retains all
inputs. Separate calls have independent storage and perform no file I/O.

The linker writes `FileAttributes`, ordered `DoABC` tags, the optional
`SymbolClass`, `ShowFrame` and `End`. Provide compiled blocks and names
accepted by the target runtime. ABC validation, definition resolution and
bytecode execution are handled when the player opens the movie. Asset
linkage and SWC inputs remain open.

[Executable C test](tests/abc_movie.c) checks two borrowed blocks and both
encodings, followed by invalid input and a failing writer.

For an explicit SWF9–43 target and FWS/CWS/ZWS encoding, use the [extended API](swl_link_abc_movie_ex.md). The original API still authors SWF9.

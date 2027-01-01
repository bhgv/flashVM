# swl_link_abc_movie_ex

Since 0.3.57 [swl_is_air_target](src/abc_movie.c) returns 1 for SWF numbers 44, 50 and 51 and 0 otherwise. It takes one unsigned and allocates nothing. For those three versions choose an AIR encoding from [swl.h](include/swl.h). Pairing an AIR version with a Player encoding or the reverse returns 0 before calling the writer. ABC stays at 46.16. The output excludes AIR descriptors, signatures and extensions.

On the [command line](src/abc_command.inc), run `swl abc out.swf main.abc --air-swf-version 51` to package main.abc as CWS. Add `--uncompressed` for FWS. Combining the selector with `--swf-version` or `--zws` exits with code 2 before opening the output. The [test](tests/check_zws.py) compares decompressed movie bodies.

[Русский](swl_link_abc_movie_ex.ru.md) · [SWL](README.md) · [Original API](swl_link_abc_movie.md).

C99 library `swl_core`, since 0.3.34. Author a one-frame movie
from compiled ABC 46.16 with an explicit SWF version and wire encoding.
It uses the original shared tag assembler.

```c
#include "swl.h"
int swl_link_abc_movie_ex(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity);
```

| Parameter | Contract |
| --- | --- |
| options, blocks/count, document_class | Original API rules. Borrowed during the call. |
| AIR | SWF 44, 50 or 51. Only SWL_ABC_AIR_FWS (16) and SWL_ABC_AIR_CWS (17). |
| swf_version (Player) | Integer 9–43, never automatically promoted. |
| encoding (Player) | SWL_ABC_FWS (0), SWL_ABC_CWS (1), SWL_ABC_ZWS (2). The last requires SWF13–43 and the enabled LZMA SDK. |
| writer/user | One call with the complete result; bytes are valid only during the callback. |
| error/capacity | Optional caller diagnostic buffer. |

Return 1 after the writer accepts the result, otherwise 0. Invalid version,
encoding, ABC header, allocation and compression failures never call the
writer. Writer rejection propagates. Inputs are unchanged. The original
API and SwlOptions layout are unchanged. This selects the container version,
**not** the complete versioned Flash class/member catalogue or ABC verifier.
SWLP1/SWC linking continues to author its previous version; compiler and
API catalogue work is a separate step.

## Example

```sh
mkdir -p build/linker
(cd build/linker && cmake ../../linker)
cmake --build build/linker
(cd build/linker && ctest -V)
# After compiling your own ABC 46.16:
build/linker/swl abc movie.swf movie.abc --swf-version 13 --zws
```

A detached build may turn SWL_ENABLE_ZWS off. FWS/CWS remain available.
[C declaration](include/swl.h) · [Implementation](src/abc_movie.c) ·
[C test](tests/abc_movie.c) · [Independent Python decoder](tests/check_zws.py).

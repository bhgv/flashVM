# Encode an existing SWF 13–31 as ZWS

[Русский](swl_encode_zws.ru.md) · [Wire format and VM decoder](../flashVM/doc/SWF13_ZWS.md)

`swl zws OUTPUT.swf INPUT.fws` converts an existing uncompressed **SWF 13–31**.
It does not author tags, change the SWF/ABC/API version, or turn a SWF 8/9
link into a Player 11 movie. Existing SWL FWS/CWS link and ABC commands remain
unchanged.

```sh
cmake -S linker -B build/linker
cmake --build build/linker
build/linker/swl zws movie.swf movie.fws
```

The independent C99 linker builds the pinned public-domain LZMA SDK encoder
from source. Detached builds must provide `-DSWL_LZMA_ROOT=/path/to/external/lzma`
along with the existing `SWL_ZLIB_ROOT` to enable export. If the SDK is absent,
the detached default disables ZWS; `-DSWL_ENABLE_ZWS=OFF` explicitly disables
it and preserves earlier FWS/CWS operations. `swl_zws_available()` reports this,
encoding returns a diagnostic without invoking the writer. Explicit ON without
SDK is a configure error. No system liblzma or VM link is required.

## C embedding

| Parameter | Contract |
| --- | --- |
| `fws`, `size` | Borrowed FWS13–31 bytes; exact UI32 FileLength; total at most 64 MiB. |
| `writer`, `user` | Callback invoked once after a successful complete encode; output valid until return. |
| `error`, `capacity` | Optional caller-owned diagnostic buffer. |
| Return | 1 after writer acceptance, 0 on invalid input, codec/limit or writer failure. |

[Declaration: swl_encode_zws](include/swl.h) · [Implementation](src/zws.c) ·
[Executable C contract](tests/zws.c) · [Independent Python decoder](tests/check_zws.py).

The first 8 bytes preserve version and decoded length, with magic ZWS.
The next UI32 is the raw LZMA1 byte count *excluding* five properties and
the first 12 bytes. The SDK writes an explicit end marker. The encoder uses
a dictionary of at most 1 MiB, one thread and a cumulative 64 MiB scratch
allocation limit, plus an output allocation capped at 64 MiB. If incompressible
input exceeds that cap, it fails rather than emitting a truncated stream.
Input is not mutated. The API validates the wire header, not tag semantics.
Only FlashVM's ordinary loader verifies the canonical SWF tags/ABC.

CLI input or encoding refusal leaves an existing output unchanged. An I/O
failure during its final writer can leave a partial file, like other SWL
commands. No automatic compression or version promotion occurs.

Tests create all data in temporary directories, check exact raw decode and
end marker using Python lzma, deterministic output, invalid versions/lengths,
callback rejection and no output on encoder failure. FlashVM's
[SWF13 ASC fixture](../flashVM/examples/actionscript/swf13_zws/README.md)
can additionally execute the SWL output in interpreter and JIT modes.

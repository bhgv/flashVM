# DVI1 input stream codec

[Русский](INPUT_STREAM.ru.md) · [SDK](README.md) · [Provider contract](../../disVM/native/media/INPUT.md)

DVI1 carries normalized input in an ordinary read-only VFS file. No new Styx operation or platform event image. The C library validates the same fixed-size record at both endpoints. It never authorizes or opens a device.

| Bytes (zero-based) | Field |
| --- | --- |
| 0–3 | ASCII DVI1 |
| 4–7 | Kind, phase, flags, text byte length (one byte each) |
| 8–11 | Unsigned code, little-endian |
| 12–19 | Signed X and Y, each 32-bit little-endian, units 1/256 stage pixel |
| 20–23 | Signed value, 32-bit little-endian |
| 24–31 | Unsigned touch X/Y sizes, 32-bit each, 1/256 stage pixel (0..INT32_MAX) |
| 32–63 | Counted UTF-8 text, remaining bytes zero |

Unused fields must be zero; no NUL inside text. Signed fields use two's complement.

| Kind | Phase | Code | Value, flags |
| --- | --- | --- | --- |
| 1 key | 0 up, 1 down/repeat | Flash key 1–255 | ASCII 0–127, flag bits 0 Caps and 1 Num |
| 2 pointer | 1 move, 2 down, 3 up | 1 primary; 2 middle (2/3 only); 3 secondary (3 only) | zero |
| 3 wheel | 0 | 0 | signed nonzero 1/256 vertical line, flags 0 |
| 4 text | 0 | 0 | 1–32 complete UTF-8 bytes, other fields zero |
| 5 reset | 0 | 0 | all other fields zero |
| 6 touch | 1 begin, 2 move, 3 end, 4 tap | 0–INT32_MAX point ID | pressure −1 unknown or 0–65536 for 0..1; flags 0 or 1 primary |

- [styxrpc_input_encode](reference/styxrpc_input_encode.md)
- [styxrpc_input_decode](reference/styxrpc_input_decode.md)
- [Wire tests](../../disVM/native/media/tests/input_wire.c)

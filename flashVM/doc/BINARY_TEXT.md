# Counted binary text: Base64 and hexadecimal

[Русский](BINARY_TEXT.ru.md) · [API index](API_INDEX.md) · [C90 tutorial](../examples/embedding/binary_text/README.md)

## Architecture and purpose

Binary packets, image data and application payloads sometimes cross text-only
interfaces. The shared C90 codec translates bytes to RFC 4648 Base64 or Base16
(hexadecimal) and back. The two functions are usable by embedded C hosts,
native callbacks and AIR 51 ByteArray bindings without depending on the VM,
thread ownership, the network, an image library or a particular frontend.
Both execution engines can call the same semantic implementation through their
ordinary native binding boundary. There is no separate JIT codec.

The caller supplies a counted input and a separate output buffer. A size query
with no output returns the exact size after validation. The caller then checks
its own budget, allocates if needed, and calls again with a sufficient buffer.
The codec does not allocate and never writes a trailing NUL. A zero-byte input
is a valid empty payload. The format is explicit; it is not guessed from text.

Base64 uses the usual alphabet and mandatory padding where necessary, with
zero unused bits in the last sextet. Hex encoding uses uppercase characters;
decoding accepts both cases. Both reject non-alphabet characters, including
embedded NUL and whitespace. URL-safe Base64 and MIME wrapping are not this
contract. This is data representation, not encryption or authentication.

## Reference

- [fvm_binary_text_encode](FVM_BINARY_TEXT_ENCODE.md)
- [fvm_binary_text_decode](FVM_BINARY_TEXT_DECODE.md)

The existing FlashVM [BitmapData.decodeImage](BITMAPDATA_DECODEIMAGE.md)
extension uses the decoder while preserving its prior compressed-image and
RGBA budgets and its undefined result for invalid text. Its input is still
required to contain an actual image. No browser policy or filesystem adapter
is involved.

## R53 compatibility boundary

The [AIR AS3 ByteArray reference](https://airsdk.dev/reference/actionscript/3.0/flash/utils/ByteArray.html)
lists `toBase64`, `toHexString`, `createFromBase64`, `createFromHexString`,
`writeBase64` and `writeHexString` for AIR 51. Those guest methods are not
enabled by this C API. Admission requires R51's separately verified AIR
profile; exact AIR tolerance, case, position, overwrite, exception behavior
and historical SDK fixtures remain to be tested before implementing the
managed adapter. The native codec intentionally uses its stricter documented
contract independently of future compatibility rules.

The [C test](../tests/binary_text.c) compares RFC 4648 examples and all 256
byte values, lengths, bad padding, malformed counted input, capacity,
overflow checks and unchanged outputs on error. The
[image regression](../tests/image_codecs_binary_text.cpp) generates a PNG
in memory and exercises the existing extension from interpreted and native
AVM1 function bodies, with native-entry counters and GC. Actual platform
results belong to the acceptance ledger, not the API declaration.

[AIR 51 ByteArray](AIR_RUNTIME.md#binary-text).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_binary_text_decode` | function | [include/flashvm/binary_text.h:56](../include/flashvm/binary_text.h#L56) |
| `fvm_binary_text_encode` | function | [include/flashvm/binary_text.h:37](../include/flashvm/binary_text.h#L37) |
<!-- source-links:end -->

# Filebytes for DisVM

[Русский](FILEBYTES.ru.md) · [File operations](FILESYSTEM.md) · [File dialog](../../ide/as3/FILE_DIALOG.md) · [Interface](../module/filebytes.m)

The IDE reads through the caller's VFS namespace. After reading, the [file service](../../ide/dis/bridge/idefileops.b) converts text to a string, encodes it again and compares every byte. The [viewer](../../ide/dis/app/desktop-viewer-files.b) encodes binary models and image imports for the existing text channel. Both can process blocks in the optional native module without exposing a path or changing the channel format.

```limbo
include "filebytes.m";
# In the caller's function
blocks := load Filebytes Filebytes->PATH;
if (blocks != nil) {
    output := array[4] of byte;
    if (blocks->encode64(array of byte "abc", output) == 4) {
        sys->print("%s\n", string output);
    }
}
```

This prints `YWJj`. Use the generated interface matching the runtime. An older host may return nil on load. The IDE then runs its original Limbo loops.

## Filebytes.utf8

`utf8(src: array of byte): int` checks an immutable caller snapshot in 1536-byte windows, revisiting up to three bytes at a boundary. Returns 1 for valid UTF-8 including empty input, NUL and supplementary characters, 0 for malformed sequences and −1 for access refusal. Rejects truncation, overlong encodings, surrogates and values above U+10FFFF. [Tests](../../ide/dis/tests/viewer-bytes.b) cover both window and record boundaries. The [sender](../../ide/dis/app/desktop-utf8.b) frames validated model bytes directly as Text.

## Filebytes.order

`order(src: array of byte, reverse: int, dst: array of byte): int` sorts records consisting of one group byte, primary key, TAB, secondary key and LF. Keys contain bytes 32–255. Comparison is bytewise. Groups and secondary keys are ascending. Nonzero reverse reverses only primary keys. Identical records retain input order. Each output byte is the corresponding zero-based source index. Accepts up to 256 rows and 262144 bytes per call. Returns the length of dst on success or −1 without modifying dst on failure. Overlap is permitted. [Implementation](filebytes_order.inc) · [Tests](../../ide/dis/tests/viewer-bytes.b).

## Filebytes.equal

`equal(left, right: array of byte): int` compares the supplied slices exactly. Each can contain 0 through Filebytes->Block (1536) bytes. Return 1 for equality, 0 for different lengths or content, and −1 for an invalid extent or failed snapshot. A nil slice is empty. The caller retains both arrays and must keep them stable during the call. Each range is captured separately. A mismatch fails strict UTF-8 validation. On −1 the IDE compares the remaining bytes in Limbo.

## Filebytes.encode64

`encode64(src, dst: array of byte): int` reads up to 1536 bytes. Supply a writable destination of exactly 4 × ceil(len src / 3) bytes, at most 2048. The result is the number written or −1 on refusal, with no output change on refusal. Output uses the standard Base64 alphabet and final equals signs. The source snapshot precedes publication, so overlapping slices work. Use whole blocks of 1536 except for the final call to keep padding at the end. On refusal the viewer continues from the first unprocessed triple.

Both operations run synchronously on the calling thread, retain no managed pointers, allocate no managed objects and perform no I/O. Use exclusive ownership of output. [Native code](filebytes.c) uses the VM's existing guarded byte operations. Cancellation between blocks follows ordinary Dis scheduling.

## Filebytes.matchName

`matchName(pattern, name: array of byte): int` compares a whole UTF-8 name with a single expanded wildcard pattern. Both inputs use the existing 1536-byte snapshot bound; -1 means fall back to Limbo on invalid UTF-8, unavailable snapshot or larger input. It folds ASCII and Russian case, supports `*`, `?`, bracket ranges and negated classes, and treats an unclosed class as literal. Brace expansion and path/recursive matching remain in Limbo. No VFS access, and no new logical filename limit.

## Checks

From the repository root, set `D` to the DisVM build directory containing `disvm` and `idefileops.dis`.

```sh
python3 ide/tests/check_viewer_bytes.py --disvm "$D/disvm" --limbo "$D/own-limbo/limbo_dis" --modules "$D"
python3 ide/tests/check_viewer_files.py --disvm "$D/disvm" --limbo "$D/own-limbo/limbo_dis"
```

The [block check](../../ide/tests/check_viewer_bytes.py) exercises the installed file module, [slice boundaries](../../ide/dis/tests/viewer-bytes.b) and Python Base64 results in both execution modes. Supply an older executable with `--disvm` and add `--portable` to require the Limbo fallback. The [file check](../../ide/tests/check_viewer_files.py) covers the directory, real OBJ, STL, SMD and a UTF-8 save and reopen beyond 4 MiB.

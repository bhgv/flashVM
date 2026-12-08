# `catalog-sbl`

[Русский](catalog-sbl.ru.md) · [DisVM debugger](../DEBUGGER.md)

Send `@SESSION catalog-sbl INDEX REVISION OFFSET` for a page of the compiled
`.bs` symbol map. Take the positive entry `INDEX` and its `REVISION` from
[`catalog`](catalog.md). The decimal `OFFSET` is a zero-based byte offset
strictly below the entry's `size`. The reply echoes `offset` and returns up to
1024 raw bytes as lowercase `hex`. Advance by the number of decoded bytes.

A stale revision, an out-of-range offset or an entry without a retained map
returns `ok:false`. A full read must retain the same revision across pages.
The VM holds up to 8 MiB of embedded maps in the catalog. Reads are available
while residents run and copy bytes independent of guest memory.

[Source map projection](../LIMBOSCRIPT-SYMBOLS.md) · [Implementation](modules.c)

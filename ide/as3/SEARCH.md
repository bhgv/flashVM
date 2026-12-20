# Find across files

[Русский](SEARCH.ru.md) · [Editor](README.md) · [Worker](ProjectSearch.as3) · [File service](../dis/app/desktop-text.b)

Choose **File → Find across files** on the right shelf of a named source.
Select up to 256 UTF-16 code units first, or place the caret on an identifier.
The search is literal and case sensitive. It starts after the current selection
or identifier, visits the other named editors and follows linked sources.
Repeat the command to continue from the highlighted result.

## Example

Save `/main.as3` with these lines.

```actionscript
include "lib/constants.as3";
trace(limit);
```

Save `var limit:int = 10;` in `/lib/constants.as3` and close that editor.
In `main.as3`, put the caret on `limit` and invoke the command. The first
line supplies the relative path. The second supplies the word. The match
opens in its own editor with `limit` selected. Close the files normally.
The search makes no disk changes.

## Scope and limits

The desktop sends drafts to their document owners before starting the AS3
worker. Reads prefer these drafts. Other paths use the workspace file service
with the same 65,536-byte limit as Open. The worker follows line-leading
`include`, `#include` and explicit imports such as `import p.C;` (which maps
to `/p/C.as`). It skips wildcard imports and lines over 512 code units.
This is a text search, including comments and strings. It does not resolve
compiler scopes or enumerate unrelated files.

The worker scans each normalized path once. It stops following links at
64 paths or after crossing 1,048,576 UTF-16 code units. An unsuccessful
partial scan reports incomplete results. The command waits for the bounded
scan with no separate cancel button. The normal window limit applies.
The editor checks the text again before selecting the result.

# Find across files

[Русский](SEARCH.ru.md) · [Editor](README.md) · [Worker](ProjectSearch.as3) · [File service](../dis/app/desktop-text.b)

Choose **File → Find across files** on the right shelf of a named source.
Select up to 256 UTF-16 code units first, or place the caret on an identifier.
The search is literal and case sensitive. It starts after the current selection
or identifier, visits other named editors, follows linked sources and
searches the starting file’s directory and its subdirectories.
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
compiler scopes.

The [directory service](../dis/app/desktop-search.b) skips names beginning
with a dot. It lists files with extensions `.as`, `.as1`, `.as2`, `.as3`,
`.b`, `.m`, `.swlp`, `.xml` and `.txt`. A file can be found with no include
or import. For example, remove the first line of `main.as3` and repeat
the example. Each invocation starts from the active editor.

The worker scans each normalized path once. It queues up to 4,096 files
and 512 directories, including the starting directory. It stops after
crossing 16,777,216 UTF-16 code units. Paths are limited to 256 code units.
Directory reads stop after 256 batches or 65,532 characters of names and
separators per directory. If no match is found and some inputs were skipped
or unreadable, the status reports an incomplete search.

Click **Cancel search** to discard the result. The current read finishes
before the worker retires. Opening a match uses a normal editor slot and
checks the text again before selecting it.

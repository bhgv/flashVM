# Limbo symbol source maps

Version **0.1.25**. [Русский](README.ru.md).

The C99 reader uses Coco/R to decode source positions from Limbo `.sbl 2.1` files.
Debuggers can look up the source span and function name for a logical Dis PC.

## Build and check

Supply an external host generator. Both bhgv/coco-r-C and the C-output frontend of [bhgv/coco-r-limbo](https://github.com/bhgv/coco-r-limbo) are supported and tested:

```sh
cmake -S compiler/limbo/symbols -B build/sblmap \
  -DCOCOR_ROOT=/host/coco-r-limbo \
  -DCOCOR_EXECUTABLE=/host/coco-r-limbo/cocor
cmake --build build/sblmap
ctest --test-dir build/sblmap --output-on-failure
build/sblmap/sblmap program.sbl
```

The [.atg](sblmap.atg) is authoritative for LF/CRLF framing and counted module/file/PC structure. Its C99 actions call the [checked decoder](src/map.c). Generated files remain in the build directory; the external scanner/runtime is not vendored. Namespacing keeps generated globals separate from other frontend libraries. Native Limbo generator execution and a Limbo implementation of this decoder are not accepted by these tests.

## Prefix and output semantics

Read header, module spelling, file count/names, PC count and one source span/group per logical Dis PC. Source spelling is [file:][line.]position,[file:][line.]position followed by a space and the statement/block identity. Omitted file and line inherit state; the stop position updates state for the next start. File IDs are zero-based; source line/column zero is preserved as authored unknown data. The reader does not invent editor-coordinate conversion or a nearest-line breakpoint rule.

A complete physical terminator is required per line. Prefix text fields are limited to 1023 bytes; table limits are 4096 files and 262144 PCs, input 4 MiB, nonnegative numbers at most 2147483647. NUL is rejected throughout input. File spellings retain spaces/tabs/opaque bytes and are never opened as OS paths. No Unicode normalization or encoding validation is implied. `prefix_bytes` ends immediately after the PC table or its zero count. The reader decodes function starts and names from the tail when it can traverse the type and declaration records. A framed tail with unavailable function data still provides source positions.

CLI output is tabular module/files/pc/prefix metadata, file rows and expanded entry rows. File values may contain tabs; consumers must retain the remainder after the first two separators. Exit 0 means a parsed map, 1 parse/output failure, 2 CLI/open/allocation setup error. A valid prefix is not proof that a complete .sbl or matching .dis is valid.

## C API and ownership

[Public C99 declarations](include/sblmap.h). The caller supplies accessible disjoint input, output and optional error storage. Parse calls share generated parser state and require external serialization; this is not a reentrant parser API. Successful maps contain independent copied strings/entries and no borrowed input. Read-only queries do not use parser globals; the owner must prevent concurrent destruction. No VM callbacks, Dis/FlashVM GC operations, sockets or filesystem reads occur in the library.

| API | Contract |
| --- | --- |
| [sblmap_parse](include/sblmap.h#L42) | Copy bounded input, parse into new ownership, publish *out only on SBL_OK. Caller retains any prior map; optional error buffer is cleared/written. SBL_INVALID, LIMIT, NOMEM or UNSUPPORTED preserve *out. |
| [sblmap_destroy](include/sblmap.h#L46) | Free a partial/complete owned map; null safe. All borrowed views expire. |
| [sblmap_module](include/sblmap.h#L50) | Borrow module spelling until destroy; null map returns null. |
| [sblmap_files](include/sblmap.h#L54) | Return file cardinality; null returns zero. |
| [sblmap_file](include/sblmap.h#L58) | Borrow one spelling until destroy; invalid index/map returns null. |
| [sblmap_count](include/sblmap.h#L62) | Return logical-PC cardinality; null returns zero. |
| [sblmap_prefix_bytes](include/sblmap.h#L66) | Return exact prefix extent; null returns zero. No claim about the tail. |
| [sblmap_entry](include/sblmap.h#L70) | Copy scalar source/group fields for one logical PC; invalid arguments or SBL_NOT_FOUND preserve caller output. |
| [sblmap_function](sblmap_function.md) | Borrow the function or method name for a logical PC. |
| [sblmap_local](sblmap_local.md) | Borrow the parameter or local name at a frame byte offset. |
| [sblmap_slot_type](sblmap_slot_type.md) | Borrow the declared type of an unambiguous frame slot. |
| [sblmap_resolve_type](sblmap_resolve_type.md) | Resolve an indexed type in the same symbol map. |
| [sblmap_find](include/sblmap.h#L83) | Find the first exact start-file/start-line match at/after first_pc. NOT_FOUND preserves output; no fuzzy/spanning-line selection. |

SBL_OK is success; INVALID is malformed input/arguments, LIMIT an admission bound, NOMEM an allocation failure, UNSUPPORTED a non-2.1 header, NOT_FOUND an absent query result. Invalid argument diagnostics may be empty; status remains authoritative. Scanner fatal paths are converted to API failures. Exhaustive allocation-fault cleanup and LeakSanitizer are not accepted in this series.

## Evidence and remaining debugger work

Seventeen Python scenarios include 4096 independently compressed spans, all prefix truncations, state/file changes, CRLF, malformed numbers/punctuation, limits, NUL, opaque tail and file spellings. The C embedding fixture checks retained ownership across 64 failure/success resets, output preservation and exact-line lookup. [Optional upstream writer test](tests/upstream_writer.py) compiles the actual upstream sblsrcconv function body in a bounded host harness and checks 4096 emitted spans. It is not a complete upstream compiler/VM boot.

```sh
python3 compiler/limbo/symbols/tests/upstream_writer.py \
  --upstream /host/Inferno-OS-bhgv --tool /host/build/sblmap
```

[Upstream references](UPSTREAM.md) distinguish Dis debug services from wm/Tk presentation. [Compiler direction](COMPILER_DIRECTION.md) records C/Limbo/CocoR and later AS requirements. The next debugger layers still need full symbol/type/local decoding, module identity/reload handling, existing Dis control adaptation, channel transport, JIT mappings and actual target execution.

[Validation checkpoint / Проверки](VALIDATION.md).

## Debugger source queries

The immutable [query implementation](src/queries.c) exposes three policies in the
[public C99 header](include/sblmap.h). Calls do not use generated parser globals;
retain the map while querying it and serialize destruction with all readers.
All failures preserve the caller's PC output. File IDs are exact numeric table
indices: `a/main.b` and `b/main.b` never alias through basename stripping.

- `sblmap_position`: first matching PC at/after `first_pc`; lexicographic
  `(line, column)` containment with inclusive endpoints. Only ordered spans in
  one file with nonzero endpoint lines participate. A zero column is valid.
- `sblmap_breakpoint`: choose the smallest authored start line in the explicit
  inclusive `[line, last_line]` window, then the smallest PC at/after `first_pc`.
  `last_line == line` disables forward sliding. This does not install a breakpoint
  or validate an instruction against a loaded module. A source start can be a
  candidate even when its stop is in another file or before the start.
- `sblmap_next_statement`: first later logical PC with a different statement ID,
  including transitions from/to ID zero. This scans map order only. It cannot
  predict executed branches, frames, calls or loops and is not Step/StepOver.

The separate [CLI](src/query_main.c) preserves the original `sblmap` TSV interface:

```sh
sblquery program.sbl position 0 12 4 0
sblquery program.sbl breakpoint 0 12 20 0
sblquery program.sbl statement 17
```

Each prints one decimal logical PC. Exit status is 0 for a candidate, 3 for no
candidate, 1 for malformed map/invalid query/output failure, 2 for usage/input I/O
failure. Numeric arguments are unsigned decimal uint32 values; signs, whitespace,
trailing bytes and overflow are rejected. Source positions retain producer units.
Queries are O(number of remaining PCs), use constant auxiliary space and never
open source filenames, process devices or executable mappings.

### Dis integration boundary

Upstream experiment was rechecked at
[`72616af5`](https://github.com/bhgv/Inferno-OS-bhgv/commit/72616af5ccb7a89473596c2a1409c1f064bc9f6e).
Its JIT work remains upstream and is not copied by this patch. Existing
[Debug source queries and stepping](https://github.com/bhgv/Inferno-OS-bhgv/blob/72616af5ccb7a89473596c2a1409c1f064bc9f6e/appl/lib/debug.b)
are the behavioral reference: `Prog.step` observes actual stack/module/frame
state, while `Sym.srctopc` also uses a legacy forward-line heuristic. Our explicit
window and lexicographic position policy are intentionally documented rather than
claiming drop-in compatibility with that heuristic. Real execution control must
remain in a Dis host adapter, with typed channel requests, module-instance identity
and PC/frame/JIT mappings. No such adapter, VM import, IDE UI or full Limbo compiler
is implemented by these source-map queries.

The compiler direction remains C99 and Limbo implementations with Coco/R `.atg`
parsers, using [coco-r-limbo](https://github.com/bhgv/coco-r-limbo) rather than
recreating its port. Current tests exercise that repository's C-host/C-output
path only. Embedded C grammar actions still require a separate Limbo implementation.

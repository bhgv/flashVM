# `catalog`

[Русский](catalog.ru.md) · [DisVM debugger](../DEBUGGER.md)

Send `@SESSION catalog 0` for the process catalog's `version`, `count` and
`partial` flag. For each decimal `INDEX` from 1 through `count`, send
`@SESSION catalog INDEX`. The reply copies the exact module `pathhex`,
`namehex`, logical `instructions`, entry `revision`, embedded map `size` in
bytes, and semicolon-delimited hex source `files` for a compiled `.bs`.

The process remembers up to 64 loaded paths. The `partial` flag reports
exhaustion of the path or embedded-map budget. Invalid indices return
`ok:false`. An entry survives module unload. Reloading its path can replace
the entry and its revision. Read the header again after enumerating and retry
if `version` changed. The query also works while residents are running.

[Embedded map pages](catalog-sbl.md) · [Implementation](modules.c)

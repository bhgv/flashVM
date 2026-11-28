# Vfsnative.scalarliveprepareanchor

[Русский](VFS-SCALAR-LIVE-PREPARE-ANCHOR.ru.md) · [Private offer catalogue](VFS-SCALAR-LOADED-PROFILE.md) · [Field-name format](../../lib/styxrpc/REF_NAMES.md)

Prepare the hidden route for an already loaded Dis module in a live-load session. The resident derives call offers and optional field names from one anchor.

```limbo
scalarliveprepareanchor: fn(anchor: Scalarloadedanchor): int;
```

The calling resident obtains `anchor` with `Vfsnative.scalarloadanchor(path)`. Retain that anchor while installing each callable export through `scalarloadedslot`. The native implementation copies the offers and names under the owner's current root before waiting for the dispatcher. A result of 1 means the route is staged. Zero means the anchor has no admissible catalogue, preparation failed, the session retired or the terminal live loader is unavailable.

The resident prepares the route once, installs the exports, and commits with `Vfsnative.scalarliveprepare(nil)`. After commit, the remote caller can open the exact generation and read its `.interface` and optional read-only `.ref-names`. The request fid owns the generation's lifetime. [Active resident](../limbo/scalarowner_loaded.b) · [Native owner](vfs/live_module_owner.c)

# fs

[Русский](../ru/fs.md)

Open, inspect and enumerate ordinary files in the FlashVM context’s mount namespace. An embedded context can use native filesystem paths and mounted trees. The paired player installs an exclusive Styx mount at `/`.

## Result and errors

Use [fs.open](fs.open.md) for a file with a byte cursor, [fs.stat](fs.stat.md) for metadata and [fs.list](fs.list.md) for a page of entries. Use [vfs](vfs.md) for the paired session’s working directory, service calls and separate Styx open profile.

## Availability

FlashVM extension for AS1/AS2. Embedders publish `fs` with `fvm_filesystem_install`. In the paired player the session is mounted at `/`, so the same call uses the mounted DisVM namespace.

[Provider guide](../../../flashVM/doc/STYX_RPC_FILESYSTEM.md) · [Implementation](../../../flashVM/src/capi/filesystem_script_c.cpp)

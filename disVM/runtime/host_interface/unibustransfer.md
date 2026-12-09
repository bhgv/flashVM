# unibustransfer

[Русский](unibustransfer.ru.md)

```c
#include <disvm/unibus_binding.h>

int unibustransfer(UnibusBinding *binding, uintptr_t previous, uintptr_t replacement);
```

Moves the root authority of a retained native `binding` between two distinct,
nonzero native owner identities. `previous` must match the live owner.
`replacement` is the new owner. The host holds both owners through the call.

The result is 1 after the move and 0 if the identities are invalid, the old
owner has retired or the binding has been revoked. The function neither consumes
nor creates a reference. The host must give the replacement its own reference
before allowing it to run.

The native binding lock serializes the move and the owner-only permission check.
No callback or transport operation runs during the move. For example, the
mounted debugger calls it while the previous root is paused and the new root
is held at entry. Existing admitted callbacks retain their normal lifetime.

[Implementation](../../host/unibus_binding.c) · [Launch bindings](README.md)

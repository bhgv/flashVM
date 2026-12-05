# Styxupload.run

[Русский](RUN.ru.md) · [API](API.md)

Declare `run: fn(mount, name: string): int` from `styxupload.m`. The mount path must be absolute. The name is a reserved image basename. The function invokes the ordinary VFS launch route `MOUNT/programs/NAME.dis` and can wait for remote completion. It returns the [VFS launch status](../../runtime/VFS-RUN.md). On a persistent upload route, `1` means success, `0` refusal, `-1` an unknown outcome and `-2` failure on the owner.

Example: `status := upload->run("/peer", "job.dis");`

[Runnable example](caller.b) · [Implementation](../../limbo/styxupload.b)

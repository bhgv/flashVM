# `--debug-at-entry`

[Русский](debug-at-entry.ru.md) · [DisVM debugger](../DEBUGGER.md)

```sh
disvm --debug-fds 3 4 --debug-at-entry --jit app.dis
```

Pass the flag with `--debug-fds` or `--debug` before the root image path.
The root owner parks at its first original Dis instruction. The status shows
`retained:true` and `steps:0`. The controller can read the module catalog and
install breakpoints. Continue or Step releases this initial stop using the
ordinary debugger controls. Without the flag the root begins executing at launch.

[Source tabs in the IDE](../../../ide/DEBUGGER.md#navigate-limbo-source)

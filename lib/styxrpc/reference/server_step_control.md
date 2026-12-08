# styxrpc_server_step_control

[Русский](server_step_control.ru.md) · [API](../include/styxrpc/control.h#L59) · [Implementation](../src/serve_control.inc) · [Control tree](control_create.md)

```c
int styxrpc_server_step_control(StyxRpcServer *server);
```

Process a cycle on the owner thread of a control tree or module-slot
server. Call between ordinary steps, for example while an application
activation awaits a debugger command. A client may open, read and write
`.state`, and open and read the optional [source](control_set_sources.md)
and [movie](control_set_movie.md) snapshots. The movie file also accepts
view commands when enabled. The root directory lists
these debugger files, allowing a mounted VFS to find them. Name lookup,
stat and normal fid cleanup remain available. Callbacks and cleanup must
be safe while the activation is suspended.

Like the regular blocking server step, this waits for wire work and
returns 1 to continue. It returns 0 for a disconnect, a server error,
an unsupported tree, NULL or attempted recursive dispatch of the same
server. It borrows `server` and uses its existing delegated transport.

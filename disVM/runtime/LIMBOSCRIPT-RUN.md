# Limboscript.run

[Русский](LIMBOSCRIPT-RUN.ru.md) · [Limbo editor workflow](../../ide/DEBUGGER.md#navigate-limbo-source)

```limbo
include "limboscript.m";
runner := load Limboscript Limboscript->PATH;
started := runner->run(image);
```

Pass the compiled NC64 Dis entry image as an array of up to 2 MiB.
The host copies the bytes and starts the entry as a child resident in the
caller's ordinary namespace with its standard I/O. It publishes the
private image under the diagnostic label `/.ide-buffer.dis` and creates
no workspace file. Use a compiled module with a regular Dis entry point.

The call returns one after successful launch or zero if the image or
launch is rejected. It acknowledges startup and returns before the child
exits. The caller retains ownership of its array.

[Redirect standard I/O with Limboscript.runstdio](LIMBOSCRIPT-RUNSTDIO.md) · [Module declaration](../module/limboscript.m)

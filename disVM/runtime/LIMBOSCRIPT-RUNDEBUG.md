# Limboscript.rundebug

[Русский](LIMBOSCRIPT-RUNDEBUG.ru.md) · [Local debugging in the IDE](../../ide/DEBUGGER.md#navigate-limbo-source)

`rundebug: fn(image, symbols: array of byte, input, output, errors: int): string;`

Load the hosted [Limboscript module](../module/limboscript.m). Pass a compiled Dis
image and the matching Limbo `.sbl`, each up to 2 MiB. The descriptor numbers
and their lifetimes follow [runstdio](LIMBOSCRIPT-RUNSTDIO.md).

```limbo
grant := runner->rundebug(image, sbl, reader.fd, writer.fd, writer.fd);
```

The child starts at a retained entry stop in the current DisVM. The caller
receives the decimal PID and a private hexadecimal session key separated by
one space. An empty result means startup failed. The child and debugger own
their copies of the image and map. The call waits for startup admission and
returns while the child is available for [debug commands](LIMBOSCRIPT-DEBUGCMD.md).

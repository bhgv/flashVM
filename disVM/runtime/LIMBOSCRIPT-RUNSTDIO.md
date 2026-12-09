# Limboscript.runstdio

[Русский](LIMBOSCRIPT-RUNSTDIO.ru.md) · [IDE console](../../ide/DEBUGGER.md#navigate-limbo-source) · [Limboscript.run](LIMBOSCRIPT-RUN.md) · [Limboscript.rundebug](LIMBOSCRIPT-RUNDEBUG.md)

`runstdio: fn(image: array of byte, input, output, errors: int): int;`

Load the hosted `$Limboscript` module declared in
[`limboscript.m`](../module/limboscript.m). Pass a compiled Dis image with
a regular entry point and at most 2 MiB of data, and three descriptor
numbers visible to the caller. Keep the corresponding file handles live
until the call returns. Input must support reading. Output and errors must
support writing and may refer to the same descriptor.

```limbo
runner := load Limboscript Limboscript->PATH;
pid := runner->runstdio(image, reader.fd, writer.fd, writer.fd);
```

The child inherits the caller's namespace and gets its own table with those
files at descriptors 0, 1 and 2. Passing pipe ends keeps the other ends in the
caller. The image is copied and loaded from memory. The function returns
the child's positive PID once startup is admitted, or zero if the image,
streams or launch are rejected. It does not wait for the program to exit.
The child holds its own file references. The caller can release its copies
after a successful call and can stop the child with `Processctl.killwait(pid)`.

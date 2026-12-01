# Export a compiled document to new files

`main.b` explains every step inline: open an actual editor document, compile its
revision through typed channels, fetch metadata, start the exporter, explicitly
create `example.dis` and `example.sbl`, and acknowledge exporter, panel and
document shutdown in dependency order.

Run `disvm --jit artifact-export.dis` or `disvm --no-jit artifact-export.dis` from
a private writable directory with matching shipped modules and Fircompiler=ON.
The example creates those two **new** files in the working directory. Existing
names fail without overwrite; use a fresh directory for another run. Failure of
one output does not roll back the other. A failed native write may leave a partial
new file. Source/history/saved state remain untouched.

Success prints `PASS artifact tutorial: binary/debug=new revision=ok owners=closed`.
Run `disvm --jit ./example.dis` to see `compiled snapshot: 42`. The `.sbl` map
keeps the logical path of the editor snapshot and its includes. The build used
the editor text and resolved `sys.m` through DisVM.

[Export contract](../../../ARTIFACT-EXPORT.md) · [Build tutorial](../build-panel/README.md).

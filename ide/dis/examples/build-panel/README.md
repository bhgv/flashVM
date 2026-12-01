# Existing-document build tutorial

`main.b` runs on the Dis interpreter and JIT. It compiles a named Limbo module
with `sys.m` through `Idebuildpanel`. The code shows how to
open an editor document, capture its revision, start private compilation services,
request optimized Dis, check both admission and compiler stage, fetch copied
binary/debug arrays, stop the panel, and finally stop the separately owned editor.
No file is created and no result is loaded or executed.

Run `disvm --jit build-panel.dis` or `disvm --no-jit build-panel.dis` beside a
matching installed module collection with `Fircompiler=ON`. Success prints
`PASS build panel tutorial: revision=ok binary=ok debug=ok owners=closed`.
An OFF host reports the missing capability after retiring its document.

To build FIR or SWF, choose a source supported by the bounded frontend for that
target. Artifact metadata reports the actual format and debug extension.
For an editor, rebuild after each source revision and use Diagnostic to obtain a
current `Idecore.Utf8Span` character range. Old revisions cannot fetch results.

The full service, concurrency/ownership limits and graphical F7/F8 controls are
documented in `BUILD-PANEL.md` in the source IDE directory or installed SDK.

# Help examples: edit, compile, test and debug

[Русский](README.ru.md) · [Global help](../../GLOBAL-HELP-FORMATS.md)

These four independent sources exercise the complete editing route without
external project assets. In installed help select a source link. In the source
preview choose **Open in editor** (AS2 reader) or **Open example in editor** (AS3 reader).
In the AS2 lesson notebook, **Links / examples** opens the same linked reader.
The document is a writable draft; the bundled help source remains unchanged.

| Language | Source | Expected output |
| --- | --- | --- |
| AS1 | [HelpAS1.as1](HelpAS1.as1) | 41 |
| AS2 | [HelpAS2.as2](HelpAS2.as2) | 42 |
| AS3 | [HelpAS3.as3](HelpAS3.as3) | HELP AS3 RUN |
| Limbo | [HelpLimbo.b](HelpLimbo.b) | HELP LIMBO RUN |

1. Select the draft and use **Build → Compile**. Check the build console.
2. Use **Build → Test/Run** to start the compiled draft; check the marker.
3. Set a source breakpoint at the trace/print statement and use **Build → Debug**.
   Use the applicable SWF or Dis debugger controls to step and inspect the state.
4. Save As to retain your changes. Reopen the example from help for a fresh copy.

Language-labelled snippets in API help also open as drafts, but may need surrounding
declarations, imports, initialisation or a full project before compilation. Linked
source files above the installed source read limit (16 KiB, including the header)
remain repository links. Additional source dependencies must be opened separately.

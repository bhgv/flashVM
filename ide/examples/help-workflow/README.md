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
declarations, imports, initialisation or a full project before compilation. Source files may have project dependencies; see below.

## Whole projects and large source files

- [ProgressDemo](../../as3/course/ProgressDemo.as3) imports its model from the local package.
- [Limbo two-file example](limbo-project/HelpProject.b) imports a local declaration; expected output: `Project value: 73`.
- [Large AS2 source](LongHelp.as2) is a generated size-regression example above 16 KiB; expected output: `2551`.

Choose **Open complete project** for a project preview. The IDE copies all listed
files to a uniquely named writable workspace directory, preserves their relative
paths and opens the entry plus sibling source editors as room permits. Other
members are accessible through the file browser. Reopening creates an independent
directory, without overwriting an earlier project. The entry remains the build target.

The previous 16 KiB help-only limit is removed. Ordinary file, document and
compiler resource budgets still apply: 4 MiB per file, 1,048,576 document
characters, and the compiler's profile-specific limits. Named AS1/AS2 builds expand relative textual includes, including nested files.
The debugger displays the frozen expanded source; per-file breakpoint mapping
is not yet available. Missing or cyclic includes fail explicitly.

An optional `help-project.json` in a project directory defines `entry` (relative
path) and `files` (array of relative paths, including resource files). Without a
manifest, explicit local imports and include directives are resolved transitively.
External SDKs and dependencies outside the project are not silently copied.

## Verification coverage

The installed catalog `examples/run.tsv` contains explicit executable
contracts. `ide/tests/check_help_editable_ui.py` opens them in the native IDE,
builds them, and checks runtime output and source-breakpoint stops in both
interpreter and JIT modes. The separate `audit_help_candidates.py` reports
potential programs and fragments without a contract; its matches are not
proof that a source is standalone. Host-dependent demos and API fragments
must be classified before expanding this suite.

- [AS1 include project](avm1-project/IncludeAS1.as1) — expected output 95.
- [AS2 include project](avm1-project/IncludeAS2.as2) — expected output 96.

The installed `examples/review.tsv` covers every editable example and retains
its origin. The review categories distinguish explicit execution contracts,
linked entry candidates, linked modules and inline code fragments. They are
heuristics rather than compatibility guarantees. Run
`ide/tests/check_help_preflight.py` against a native installation and its
Limbo compiler to stage candidate source trees and report compilation stages.
Preflight does not execute programs or establish debugger coverage.
[Project import tutorial](PROJECT-OPEN.md) · [Compiler service](../../COMPILER-SERVICE.md)

Baseline (FlashVM 0.2554): 550 staged candidates, 230 accepted by the native
compiler and 320 source-stage rejections; 18 explicit run/debug contracts.
These counts cover the installed catalog in this build, not all Flash APIs.

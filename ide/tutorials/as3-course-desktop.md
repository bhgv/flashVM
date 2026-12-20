# Build and run on desktop

![AS3 → ABC → SWF 9 → FlashVM](images/as3-course-desktop.svg)

AS3 is the language. ABC is AVM2 bytecode in SWF 9. FlashVM loads the SWF, constructs the document class and dispatches events. The IDE and the course's build.b use the project FIR and SWL pipeline. The syntax checker `as3_parse` checks grammar. Linking produces the runnable SWF.

Use `./build-workspace.sh --projects desktop-ide` with the first-steps guide. The course reference gives the exact commands for the sample movies. Run ProgressDemo in the desktop player with `--no-jit` and then `--jit`. Click the panel and check wraparound in both modes. Verify both Test Movie and standalone playback.

**Exercise.** Build in a new directory without cached movies. Record the version, arguments and behavior. For another desktop OS, use a matching native player or embed FlashVM. The SWF stays portable.

[AS3 course](../as3/course/README.md) · [Reference](../../flashVM/README.md) · [`build.b`](../as3/course/build.b)

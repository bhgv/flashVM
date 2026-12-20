# Editor and debugging

![Source → Breakpoint → Watch](images/as3-course-debug.svg)

Open the entry source and named dependencies. Compile checks the source, Build links the project with its open named drafts, and Run opens the movie. On failure, read the log and jump to First error. Rebuilding after fixing an early error often clears dependent messages.

In ProgressDemo, place a breakpoint at the assignment to `this.done`. Choose **Debug → Start debugger** and click the panel. Compare its value before and after a step. Use the stack, locals and Watch. For an unresolved breakpoint, confirm the debugger has the intended revision and the line executes.

**Exercise.** Change 6 to 5. Find why the full bar disappears. Check the repair with two complete click cycles and repeat with the other VM mode.

[AS3 course](../as3/course/README.md) · [Reference](../as3/README.md) · [`ProgressDemo.as3`](../as3/course/ProgressDemo.as3)

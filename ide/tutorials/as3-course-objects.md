# Classes and events

![mouseDown → advance() → repaint()](images/as3-course-objects.svg)

Open both `ProgressDemo.as3` and `model/nextStep.as3`. In ProgressDemo, the document class holds the state `done` and imports the transition function `nextStep`. Extending MovieClip supplies graphics, events and a timeline. `this` refers to the current object. `private` keeps details inside the class. Store a public document class in the matching file.

`addEventListener` registers a named handler. Clicking the dark panel changes the model, `repaint` redraws the bar and trace prints the new step. Expected clicks print 1, 2, 3, 4, 5, 0. Stage coordinates grow right and down. MovieClip can own children through `addChild`, and graphics belong to their display object.

**Exercise.** Give the final step a different fill. Add a reset operation beside nextStep and verify its calculations separately from drawing. Remove a listener with the same function and capture flag. Register listeners outside repaint.

[AS3 course](../as3/course/README.md) · [Reference](../dis/examples/as3-inheritance/README.md) · [`ProgressDemo.as3`](../as3/course/ProgressDemo.as3)

# Functions, arrays and loops

![Array → for → progress()](images/as3-course-functions.svg)

In `Steps.as3`, three elements have indices 0, 1 and 2. The condition `index < tasks.length` stops the loop at the upper limit. Each array element represents one task. Predict the completed count before running.

`progress(done:int, total:int):Number` takes two arguments and returns a Number. The `total <= 0` guard defines the empty case. `return` ends the call. The method computes a fraction and the caller decides how to present it.

**Exercise.** Test an empty array, all tasks done and none done. Extract the counting loop into a helper. Check that two out of three gives approximately 0.6667.

[AS3 course](../as3/course/README.md) · [Reference](../COMPILER-SERVICE.md) · [`Steps.as3`](../as3/course/Steps.as3)

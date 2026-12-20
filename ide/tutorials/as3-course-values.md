# Values, types and conditions

![12.5 × 3 → 37.5 − 5 → 32.5](images/as3-course-values.svg)

Open `Hello.as3`. The player creates one `Hello` instance and calls its constructor. Edit inside that constructor for now. `var price:Number = 12.5` names a fractional value. `int` is signed, `uint` is unsigned, `Boolean` holds true or false, and `String` holds text.

`=` assigns, `==` compares, and `===` compares with type taken into account. `if (total >= 30)` runs its block only when true. The original inputs print 32.5. Quantity 2 prints 25. Use `const` for the threshold once it becomes fixed.

**Exercise.** Test exactly 30, just below 30 and zero. Add an `else` message. For money in a real app, consider integer minor units with an explicit rounding rule.

[AS3 course](../as3/course/README.md) · [Reference](../../compiler/as3/README.md) · [`Hello.as3`](../as3/course/Hello.as3)

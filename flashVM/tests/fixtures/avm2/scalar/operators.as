/* Copyright (c) 2026 bhgv
 * EN: Check masked shifts, bitwise operators and ordered comparisons in scalar AS3.
 * RU: Проверить маскированные сдвиги, битовые операции и упорядоченные сравнения в скалярном AS3.
 */
var fraction:Number = 2.5;
var minus:Number = -1;
var left:Number = 17;
var right:Number = 33;
var zero:Number = 0;
var unordered:Number = zero / zero;
trace(left << right);
trace(minus >> right);
trace(minus >>> right);
trace(left & 3);
trace(left | 3);
trace(left ^ 3);
trace(~left);
trace(left % 5);
trace(fraction >= 2.5);
trace(fraction > 3);
trace(fraction <= 2.5);
trace(fraction < 2.5);
trace(fraction == 2.5);
trace(fraction != 2.5);
trace(unordered == unordered);
trace(unordered <= 0);
trace(0 >= unordered);

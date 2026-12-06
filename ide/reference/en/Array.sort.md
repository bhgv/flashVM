# Array.sort

[Русский](../ru/Array.sort.md)

Sort an Array by the default ordering or a caller’s comparison function.

## Syntax

```actionscript
values.sort([options:Number]):Object
values.sort(compareFunction:Function[, options:Number]):Object
```

## Parameters

- `compareFunction` — Optional function receiving two values. Return a negative number to order the first before the second, zero for equal order, or a positive number to put it after the second.
- `options` — Numeric flag mask. Default zero compares string representations in ascending order. Combine distinct flags from [CASEINSENSITIVE](Array.CASEINSENSITIVE.md), [DESCENDING](Array.DESCENDING.md), [UNIQUESORT](Array.UNIQUESORT.md), [RETURNINDEXEDARRAY](Array.RETURNINDEXEDARRAY.md) and [NUMERIC](Array.NUMERIC.md).

## Result and errors

Normally reorders and returns the receiver. Indexed mode returns source indices in sorted order and leaves the receiver’s order intact. A unique sort with a duplicate comparison key returns zero. The loaded profile can call a comparator multiple times and bounds the overall work. Keep side effects out of the comparator.

## Availability

Classic sort from Flash Player 5. Named flag constants from Player 7. Available in the FlashVM AVM1 library.

## Example

Prints `4,12,40` by comparing the numbers as numbers.

```actionscript
var sizes = [40, 4, 12];
sizes.sort(Array.NUMERIC);
trace(sizes.join());
```

[Array.sortOn](Array.sortOn.md) · [Array.RETURNINDEXEDARRAY](Array.RETURNINDEXEDARRAY.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_ARGUMENTS.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#sort%28%29)

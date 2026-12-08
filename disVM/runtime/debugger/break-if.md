# `break-if`

[Русский](break-if.ru.md) · [DisVM debugger](../DEBUGGER.md)

Send `@SESSION break-if PID PC PATHHEX INSTRUCTIONS PLAN`. `PID` selects a
resident. `PC` is the zero-based logical instruction index in the module
whose exact lowercase hex path is `PATHHEX`. `INSTRUCTIONS` is the expected
instruction count. The point replaces an existing point at that coordinate
and shares the limit of 16 points per resident. Use `clear PID PC PATHHEX`
to remove it.

The controller compiles `PLAN` to a prefix tree. `&;` and `|;` take two
subtrees. `!;` takes one. Each leaf is `KIND:OP:OFFSET:INDEX:VALUE;`.
`KIND` is `w` for a signed word, `b` for a byte, `r` for a real or `p` for a
reference. `OP` is `e`, `n`, `l`, `g`, `L` or `G` for equality, inequality,
less, greater, less-or-equal or greater-or-equal. `OFFSET` is a decimal byte
offset in the frame and `INDEX` is `-1` for the slot itself or a zero-based
numeric array index. `VALUE` is a decimal literal. For a `p` leaf use index
`-1`, value `0`, and operation `e` or `n` for a comparison with `nil`.

For example `&;p:n:72:-1:0;w:e:72:1:42;` checks that the array in slot 72
is present before comparing element 1 with 42. A plan can contain up to
24 nodes, including at most eight comparison leaves. A malformed command
or invalid coordinate returns `ok:false`. A matching point stops before
the instruction. A false result continues execution. An unavailable operand
needed by the evaluation stops the owner with `guard_error:true` in `status`.

[Conditions in the IDE](../../../ide/DEBUGGER.md#navigate-limbo-source) · [Native application](condition_apply.c)

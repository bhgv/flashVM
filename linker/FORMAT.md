# SWO1 and SWA1 formats

All integer fields are unsigned little endian, without C structure padding.
SWO1 carries AVM1, not FIR or serialized memory addresses.

| Offset | SWO1 field |
| --- | --- |
| 0 | Four bytes `SWO1` |
| 4 | u32 version = 1 |
| 8 | u32 requirements: bit 0 FlashVM channels; other bits rejected |
| 12 | u32 module-name byte length, 1..255 |
| 16 | u32 AVM1 byte length, 1..2 MiB |
| 20 | u32 FNV-1a of name followed by AVM1 bytes |
| 24 | ASCII module name, without NUL, then AVM1 bytes |

Name syntax: `[A-Za-z_][A-Za-z_0-9.]*`. FNV-1a starts at 2166136261 and
updates `(hash XOR byte) * 16777619` modulo 2^32; it detects accidental corruption,
not authentication. The final instruction is ActionEnd. Record boundaries,
Push payloads and branch targets are validated; unknown opcodes fail. This is
the current FIR backend's instruction profile, not all of AVM1.

SWA1 starts with four bytes `SWA1`, u32 version=1, u32 count (1..4096), then count records
`[u32 SWO1 size][SWO1 bytes]`. Trailing bytes fail. Module names identify v1
initializers; function-call relocations are not defined yet. SWF8 contains one
DoAction per object, then ShowFrame and End. Intra-object jumps need no changes.

An anonymous `DefineFunction` may declare up to eight distinct ASCII
parameter names and contains one nested action block. The code size must
match the enclosing record. `ActionReturn` is admitted inside the nested
block. Branch targets stay in their own block, which ends with ActionEnd.

FIR functions can use `DefineFunction2` with named parameters, zero flags
and a private register bank. `StoreRegister` and the register form of `Push`
address nonzero slots below the current function's declared register count.
[Action validation](src/action_validation.inc)

SWL 0.3.2 also accepts AVM1 Divide (0x0d), used by FIR f64.div.

Standard AVM1 BitXor (0x62) is accepted alongside BitAnd/BitOr for signed32 FIR output; SWO1/SWF8 formats are unchanged. Стандартный BitXor принимается без изменения форматов.

SWL 0.3.13 accepts standard AVM1 Not (0x12) for strict FIR bool.not. SWO1/SWF8 formats are unchanged; validation preserves exact action bytes. / Стандартный Not принимается без изменения форматов; байты действий сохраняются.

[Action validation](src/action_validation.inc) accepts AVM1 `GetMember` (0x4e) for
computed-property reads. Its action record has no payload.

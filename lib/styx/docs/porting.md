# Porting and embedding

Copyright (c) 2026 bhgv

[Русский](porting.ru.md) · [Guide](../README.md) · [API](index.md)

| Layer | Requirements | Boundary |
| --- | --- | --- |
| Styx::codec | C99, exact uint32/uint64,8-bit bytes, byte/string primitives | Original 9P codec; no allocator/OS/threads |
| Unibus::wire | C89,8-bit bytes, caller buffers, portable32-bit limbs | Existing framing/state machines; no allocator/OS/threads |
| Hosted Styx | Linux libc/libm/pthread | x86, amd64, ARMv7 hard-float, arm64, RV32 double-float ABI, riscv64 |
| Unibus::queues | C99, malloc/free, pthread | Native waiting/reordering, not an interpreter scheduler |

For an MCU, first build the minimal codec target. The application provides physical read/write/wait/poll, memory, session/fid ownership and callback policy. Never change wire endian/field widths to match native types. DMA/ISR callbacks must not call blocking hosted functions; transfer ownership to a normal service worker. SPI/I2C/CAN/radio can need a packet/reliability adapter before an ordered-stream protocol.

The copied library builds independently. The installed CMake SDK owns its
namespaced targets and headers.

## The 32-bit Linux ports

The hosted build selects the original non-graphical POSIX `lib9` sources
from the Inferno `mkfile` and uses the original Styx dispatcher. ARMv7 uses
the pinned Inferno ARM header and its FPSCR fields. The x86 port uses
x87 controls and updates MXCSR when the compiler emits SSE. RV32 uses
the FCSR rounding and status fields for its double-float ABI. The
futex adapter supplies kernel time64 timeouts on 32-bit libc and can use
the old time32 syscall for representable waits on older kernels.
[Source selection](../support/sources.py) · [ARM source header](../vendor/inferno/Linux/arm/include/lib9.h) · [FP controls](../ports/linux32/fp.c) · [Futex ABI](../ports/posix/futex.h)

Configure the library with `STYX_HOSTED=ON` and point
`CMAKE_CROSSCOMPILING_EMULATOR` at the matching user-mode QEMU. Run CTest
for the original protocol tests, rounding, 64-bit offsets, frame sizes,
and the descriptor-free carrier. The original `native64` oracle remains
in the 64-bit suites because its callback reports a count above `ULONG_MAX`
on ILP32. The 32-bit suites exercise wide offsets in the original stream,
directory and deferred-read fixtures. Use the same target toolchain for
the SDK and every consumer.

## Source and licenses

SOURCES.jsonl records the source path and prepared-algorithm hash before layout. Export checking compares executable tokens after readable_parts expansion; comments/layout and inserted braces are not algorithm edits. This does not replace behavioral tests. Original Inferno licenses remain separate from bhgv MIT additions.

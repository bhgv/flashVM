# SWF32 / Flash Player 21 (R33)

[Русский](SWF32_SUBSET.ru.md) · [SWF31](SWF31_SUBSET.md) · [SWF33](SWF33_SUBSET.md) · [Stage3D](AVM2_STAGE3D.md)

<a id="targets"></a>
## Context3D.totalGPUMemory

SWF32 selects FP21 (2100) in AUTO. The effective caller must reach
FP21 to read this property, including across Loader domains. The
read-only Number is zero on the software Stage3D provider. Older callers
cannot reflect or read the member. A disposed generation has no live
device. Obtain the replacement handle on context creation.

The native budget tracks resource payload on the CPU. Request a snapshot
by [plane](FVM_STAGE3D_MEMORY.md) or by [device](FVM_GRAPHICS_DEVICE_MEMORY.md).
A live 2×2 RGBA8 surface pair uses 32 bytes. With four color samples and
D24S8 per sample this becomes 32 + 64 + 64 = 160 bytes. A texture target
adds its temporary attachments separately. Binding a resource twice does
not increase storage. In-flight driver deletion and physical VRAM queries
remain open for hardware providers.

[Context3D reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#totalGPUMemory)
· [FP21 SDK delta](PLAYERGLOBAL_FP20_30.csv)
· [684 mixed-domain probes](../tests/avm2_stage3d_zoom.cpp)
· [128 loss cycles](../tests/graphics_memory.c)

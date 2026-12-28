# fvm_graphics_texture_sample

[Русский](FVM_GRAPHICS_TEXTURE_SAMPLE.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Texture tutorial](../examples/embedding/graphics_textures/README.md)

## Purpose

Read normalized RGBA from an existing provider texture without a GPU, a
window or shader state. This is the deterministic, explicit-level reference
sampling primitive used by the [AGAL1 tex instruction](GRAPHICS_TEX_PROGRAM.md).

## Syntax

```c
#include "flashvm/graphics_sampler.h"

FVM_Result fvm_graphics_texture_sample(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    double u, double v, FVM_GraphicsTextureWrap wrap_u,
    FVM_GraphicsTextureWrap wrap_v, FVM_GraphicsTextureFilter filter,
    double out_rgba[4]);
```

Link the FlashVM library. No additional libraries or provider ABI revision.

| Parameter | Meaning |
| --- | --- |
| device | Existing owner-thread graphics device. Borrowed, not retained. |
| texture | Live texture token of this device; raw/vertex/index buffers are not textures. |
| face | Zero-based face, 0 for 2D and 0–5 for cube. Explicit face, not a 3D direction. |
| level | Zero-based existing mip, 0 is the base image. No automatic mip generation or selection. |
| u, v | Finite normalized coordinates, increasing right/down. Texel (i,j) center is ((i+0.5)/width,(j+0.5)/height). |
| wrap_u, wrap_v | Independent addressing: [FVM_GRAPHICS_TEXTURE_CLAMP](../include/flashvm/graphics_sampler.h#L28) extends edge texels, [FVM_GRAPHICS_TEXTURE_REPEAT](../include/flashvm/graphics_sampler.h#L29) wraps every unit. |
| filter | [FVM_GRAPHICS_TEXTURE_NEAREST](../include/flashvm/graphics_sampler.h#L19) chooses one texel; [FVM_GRAPHICS_TEXTURE_LINEAR](../include/flashvm/graphics_sampler.h#L20) interpolates four adjacent texels (bilinear). |
| out_rgba | Caller-owned storage for four doubles, R,G,B,A in [0,1], straight alpha; no conversion to or from sRGB. |

## Results and execution

[FVM_OK](../include/flashvm/flashvm.h#L44) means all four channels were written. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers
null pointers, invalid/foreign/expired textures, bad face/level, nonfinite
coordinates and unknown enum values. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) means the provider has
no geometry byte-read extension. Any provider read failure propagates.
Every failure leaves all four output values unchanged. The function neither
allocates persistent storage nor modifies texture bytes, device state or
budgets. It performs one or four synchronous four-byte provider reads;
call only in the device owner's thread, with no recursive device/VM calls.
The CPU provider works on an unconfigured device. Hardware providers with a
read extension can support this reference path; per-texel readbacks are not
a hardware-accelerated drawing strategy.

## Sampling rule and example

Clamp coordinates to [0,1] or reduce them to their fractional part for
repeat. Nearest chooses floor(u*width), adjusted at the edge. For linear,
x=u*width-0.5, y=v*height-0.5; floor(x/y) chooses the first taps and the
fractional parts choose their weights. Address both neighboring indices
independently, including across a repeat seam. Interpolate each byte channel
then divide by 255. A 1x1 level always returns its one texel, including for
linear and repeat addressing.

```c
double rgba[4];
/* texture is the live token populated by fvm_graphics_texture_upload. */
FVM_Result result = fvm_graphics_texture_sample(device, texture, 0, 0,
    0.5, 0.5, FVM_GRAPHICS_TEXTURE_CLAMP, FVM_GRAPHICS_TEXTURE_CLAMP,
    FVM_GRAPHICS_TEXTURE_LINEAR, rgba);
```

For a 2x2 texture this position averages four texels. The runnable linked
tutorial uploads one mip on cube face 5 and reads its known RGBA values.
No cube-direction mapping, trilinear or anisotropic filtering, compressed
ATF textures, AGAL tex instruction, or GPU texture binding is claimed.

See [create](FVM_GRAPHICS_TEXTURE_CREATE.md),
[upload](FVM_GRAPHICS_TEXTURE_UPLOAD.md), [level](FVM_GRAPHICS_TEXTURE_LEVEL.md)
and [dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_TEXTURE_CLAMP` | enum constant | [include/flashvm/graphics_sampler.h:28](../include/flashvm/graphics_sampler.h#L28) |
| `FVM_GRAPHICS_TEXTURE_LINEAR` | enum constant | [include/flashvm/graphics_sampler.h:20](../include/flashvm/graphics_sampler.h#L20) |
| `FVM_GRAPHICS_TEXTURE_NEAREST` | enum constant | [include/flashvm/graphics_sampler.h:19](../include/flashvm/graphics_sampler.h#L19) |
| `FVM_GRAPHICS_TEXTURE_REPEAT` | enum constant | [include/flashvm/graphics_sampler.h:29](../include/flashvm/graphics_sampler.h#L29) |
| `fvm_graphics_texture_sample` | function | [include/flashvm/graphics_sampler.h:47](../include/flashvm/graphics_sampler.h#L47) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:82](../include/flashvm/graphics_texture.h#L82) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureFilter` | enum | [include/flashvm/graphics_sampler.h:17](../include/flashvm/graphics_sampler.h#L17) |
| `FVM_GraphicsTextureWrap` | enum | [include/flashvm/graphics_sampler.h:26](../include/flashvm/graphics_sampler.h#L26) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->

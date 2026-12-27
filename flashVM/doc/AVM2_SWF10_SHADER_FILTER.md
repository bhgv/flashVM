# SWF 10 ShaderFilter geometry

[Русский](AVM2_SWF10_SHADER_FILTER.ru.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.md) · [C API](PBJ_FILTER_BOUNDS.md) · [Tutorial](../examples/actionscript/swf10_shader_filter/README.md) · [Adapter](../src/avm2/shader_filter.cpp)

`flash.filters.ShaderFilter` is a managed native subclass of BitmapFilter admitted at SWF 10. Its constructor accepts an optional Shader reference (default null). The writable shader field preserves identity, and leftExtension, rightExtension, topExtension and bottomExtension are signed int slots initialized to zero. The inherited clone currently returns null as in the historical compatibility implementation. References are kept in managed object slots. Shader assignment also creates a private [execution snapshot](../src/avm2/shader_snapshot.cpp): program, parameter arrays, input dimensions and bindings. Public Shader changes take effect after reassignment; the contents of retained image objects are captured during execution. This follows the [Adobe ShaderFilter description](https://www.3gpp2.org/cfdocs/htmldocs/ASDoc/flash/filters/ShaderFilter.html) of an internal copy while preserving the public reference. [Tutorial](../examples/actionscript/swf10_shader_filter_snapshot/README.md).

`BitmapData.generateFilterRect(sourceRect:Rectangle, filter:BitmapFilter):Rectangle` uses the full bitmap dimensions for ShaderFilter, independently of sourceRect. For a 100 × 80 bitmap and left/top/right/bottom extensions 5/6/7/8 it returns (-5,-6,112,94). Negative extensions remain signed. The finite C formula intentionally avoids signed wrap. These geometry and clone observations are consistent with the [independent Ruffle compatibility implementation](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/core/src/avm2/globals/flash/filters/ShaderFilter.as) and [generateFilterRect regression](https://github.com/ruffle-rs/ruffle/blob/f6e1b2d7f1350948931688b242840338887be56a/tests/tests/swfs/avm2/bitmapdata_generatefilterrect/output.txt); not an exhaustive historical Flash comparison.

## Finite CPU raster profile

`BitmapData.applyFilter(source, sourceRect, destPoint, filter)` executes a filter when sourceRect has zero x/y and finite width/height (rectangle dimensions are ignored), extensions are signed pixel counts, destPoint is converted to an AS3 signed word, PBJ output is float3/4 and the first declared texture has four channels. The first declared texture is overridden by source instead of its assigned ShaderInput, others use current ShaderData inputs. Outside centers return zero. Sources are snapshotted before execution, so in-place application is allowed. The same [grid service](../src/avm2/shader_grid.cpp) serves ShaderJob and ShaderFilter. The result is translated and clipped with the common C geometry, destination pixels outside the region are preserved and RGBA uses the common converter. No partial result on execution or budget failure. [Tutorial](../examples/actionscript/swf10_shader_filter_apply/README.md).

The [extended grid C API](FVM_PBJ_FILTER_EXTENDED_GRID.md) plans the whole
source-local output: the first center is (0.5 − leftExtension, 0.5 − topExtension),
the original source origin remains at destPoint and each sample step is one pixel.
Positive extensions enlarge the result and negative extensions crop it. PBJ sees
the unmodified source snapshot; outside it the same zero sampling policy applies.
The enlarged grid is evaluated privately before clipping and pixel conversion, so
offscreen samples still consume work and can fail a numerical plan. A nonpositive
extent is a no-op after validating the program and output arity, without preparing
texture bindings; an unrepresentable or over-budget positive grid fails without
destination publication. This is the explicit finite FlashVM CPU application
profile based on the [documented extent purpose](https://m.3gpp2.org/cfdocs/htmldocs/ASDoc/flash/filters/ShaderFilter.html),
not independently measured historical extension placement.

Nonzero-origin sourceRect and nonfinite rectangle dimensions explicitly reject. GPU/async, historical alpha and complex coordinate comparisons remain open. Zero-origin behavior follows the observation in [the compatibility implementation](https://github.com/ruffle-rs/ruffle/blob/f6e1b2d7f1350948931688b242840338887be56a/core/src/avm2/globals/flash/display/bitmap_data.rs); nonzero origin and hardware differences need separate historical verification.
[Affine PBJ grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Retained Shader painting](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).

Texture snapshots and clipped publication use the [straight RGBA C API](FVM_PBJ_RGBA8_TEXTURE.md) and [region C API](FVM_PBJ_FLOAT_RGBA8_REGION.md). They retain no VM objects, accept row pitch, and leave the destination unchanged on invalid visible cells. These are building blocks of the detached scene filter.

The [native detached PBJ layer](PBJ_SHADER_LAYER.md) now executes copied multi-texture filters over a raster recording. Since 0.2621 the owner-local setter of DisplayObject.filters uses this renderer; mixed filter order and copied typed getter are verified in the [scene tutorial](../examples/actionscript/swf10_shader_filter_layer/README.md). Null or invalid programs and unsupported layer texture profiles reject before changing the list. Since 0.2623 the setter captures additional ShaderInput objects at scene assignment; getter inputs are independent LE ByteArrays. See the [multi-texture tutorial](../examples/actionscript/swf10_shader_filter_layer_textures/README.md). The current layer limitations and getter behavior are described in [the native layer reference](PBJ_SHADER_LAYER.md).

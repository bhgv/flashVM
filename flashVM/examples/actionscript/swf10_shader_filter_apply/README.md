# Apply a ShaderFilter to BitmapData (SWF 10)

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [C bounds/clip](../../../doc/PBJ_FILTER_BOUNDS.md)

[ShaderFilterApplyMovie.as](ShaderFilterApplyMovie.as) assembles a small sampled PBJ program in memory. The first declared texture receives the entire source bitmap, even if its managed ShaderInput points elsewhere. The first trace tests transparent outside sampling; the second tests clipped negative destination offsets and unchanged managed input. The third transposes a bitmap in place. The nonzero-origin call still rejects. Subsequent traces cover asymmetric extension, clipping without changing shader coordinates, negative extension, empty output, and aliased sources with shifted extended output.

Use the SWF 10 ASC runner from [ShaderJob](../swf10_shader_job/README.md), replacing the movie path. Compare [trace](ShaderFilterApplyMovie.trace.txt) in interpreter and real JIT.

This finite CPU profile requires zero-origin sourceRect, signed extensions according to the [portable extended-grid profile](../../../doc/FVM_PBJ_FILTER_EXTENDED_GRID.md), destination coordinates converted to int32 and float3/4 output. It does not claim complete Flash GPU/alpha or sourceRect behavior.

# Apply a ShaderFilter to BitmapData (SWF 10)

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [C bounds/clip](../../../doc/PBJ_FILTER_BOUNDS.md)

[ShaderFilterApplyMovie.as](ShaderFilterApplyMovie.as) assembles a small sampled PBJ program in memory. The first declared texture receives the entire source bitmap, even if its managed ShaderInput points elsewhere. The first trace tests transparent outside sampling; the second tests clipped negative destination offsets and unchanged managed input. The third transposes a bitmap in place. The final two show explicit rejection of currently unsupported nonzero origin and extensions.

Use the SWF 10 ASC runner from [ShaderJob](../swf10_shader_job/README.md), replacing the movie path. Compare [trace](ShaderFilterApplyMovie.trace.txt) in interpreter and real JIT.

This finite CPU profile requires zero-origin sourceRect, zero extensions, destination coordinates converted to int32 and float3/4 output. It does not claim complete Flash GPU/alpha or sourceRect behavior.

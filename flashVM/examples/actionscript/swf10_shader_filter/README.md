# ShaderFilter descriptor and bounds (SWF 10)

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [C bounds](../../../doc/PBJ_FILTER_BOUNDS.md)

[ShaderFilterMovie.as](ShaderFilterMovie.as) constructs a typed filter, checks inheritance and shader reference identity, then uses signed extensions with a 100 × 80 BitmapData. The source rectangle (even one outside the bitmap) does not change the result. The example tries a nonzero-origin subrectangle and a display filter without a program; these raise errors without mutation. For a valid scene assignment see the [layer tutorial](../swf10_shader_filter_layer/README.md). For actual full-bitmap application see [the next tutorial](../swf10_shader_filter_apply/README.md).

Use the SWF 10 ASC command from [ShaderJob](../swf10_shader_job/README.md), replacing the movie path with this source. Compare [expected trace](ShaderFilterMovie.trace.txt) in interpreter and native JIT. The file is compiled only at test/build time.

# PBJ vector operations (SWF 10)

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_vector/README.md)

[ShaderVectorMathMovie.as](ShaderVectorMathMovie.as) assembles five vector shaders: length of (3,4,0) into one cell, normalize, dot and distance replicated over selected output lanes, and cross product with self-swizzle. Normalization of the zero vector explicitly rejects and preserves the previous result.

Use the SWF 10 ASC runner from [ShaderJob](../swf10_shader_job/README.md) with this source. Compare [trace](ShaderVectorMathMovie.trace.txt) in interpreter and real JIT.

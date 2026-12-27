# Finite math in ShaderJob (SWF 10)

[Русский](README.ru.md) · [C math plan](../../../doc/PBJ_FLOAT_PLAN.md) · [C example](../../embedding/pbj_math/README.md)

[ShaderMathMovie.as](ShaderMathMovie.as) assembles a float4 shader with sine, square root, fraction relative to floor and base-two exponential in separate lanes. A two-pixel job produces the same four values twice. An invalid square-root input then demonstrates whole-target rollback in the raw numeric Vector.

Use the SWF 10 ASC runner from [ShaderJob](../swf10_shader_job/README.md) with this source. Compare [trace](ShaderMathMovie.trace.txt) in interpreter and real JIT. No compiled fixture is tracked.

# Synchronous ShaderJob texture snapshots (SWF 10)

[Русский](README.ru.md) · [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) · [Sampled C plan](../../../doc/PBJ_SAMPLE_PLAN.md)

Open [ShaderTextureMovie.as](ShaderTextureMovie.as). A source-built PBJ program uses texture index 7 and two coordinates. The first job transposes a 2 × 2 BitmapData in place. The second reads raw little-endian ByteArray cells with fixed source dimensions, preserving cursor and extending edge samples. The third uses the same Vector.<Number> for input and output, then checks insufficient size and nonfinite input errors without mutation.

Use the SWF10 ASC runner from [the raw target tutorial](../swf10_shader_job/README.md), replacing the movie path with this source. Compare [trace](ShaderTextureMovie.trace.txt) in interpreter and real JIT.

The CPU profile snapshots declared textures before execution. BitmapData uses its actual dimensions and normalized straight RGBA channels. Raw inputs require width/height and sufficient finite cells (LE words for ByteArray). The common C sampler clamps at the edge for ShaderJob; alpha and rounding for all historical programs remain unverified. No compiled fixture is tracked.

# Synchronous ShaderJob texture snapshots (SWF 10)

[Русский](README.ru.md) · [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) · [Sampled C plan](../../../doc/PBJ_SAMPLE_PLAN.md)

Open [ShaderTextureMovie.as](ShaderTextureMovie.as). A source-built PBJ program uses texture index 7 and two coordinates. The first job transposes a 2 × 2 BitmapData in place. The second reads raw little-endian ByteArray cells with fixed source dimensions, preserving cursor and extending edge samples. The third uses the same Vector.<Number> for input and output, then checks insufficient size and nonfinite input errors without mutation.

Use the SWF10 ASC runner from [the raw target tutorial](../swf10_shader_job/README.md), replacing the movie path with this source. Compare [trace](ShaderTextureMovie.trace.txt) in interpreter and real JIT.

The CPU profile snapshots declared textures before execution. BitmapData uses its actual dimensions and normalized straight RGBA channels. Raw inputs require width/height and sufficient finite cells (LE words for ByteArray). The common C sampler clamps at the edge for ShaderJob; alpha and rounding for all historical programs remain unverified. No compiled fixture is tracked.

In verifyWideChannels, prepare 24 consecutive numbers, 12 per row. wideProgram declares 1–4 channels but performs an RGBA sample, dividing every result lane by R of the full-mask scalar uniform. The uniform type consumes one cell; its tail is zero. Vector and ByteArray receive exactly 24 numbers and 96 bytes; every cell is compared. Independent historical float2/3/4 PBJ files are also checked by the C test. The original float1 program dividing unused lanes by zero is not admitted by the finite profile yet; the R-broadcast variant passes.

# Synchronous ShaderJob texture snapshots (SWF 10)

[Русский](README.ru.md) · [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) · [Sampled C plan](../../../doc/PBJ_SAMPLE_PLAN.md)

Open [ShaderTextureMovie.as](ShaderTextureMovie.as). A source-built PBJ program uses texture index 7 and two coordinates. The first job transposes a 2 × 2 BitmapData in place. The second reads raw little-endian ByteArray cells with fixed source dimensions, preserving cursor and extending edge samples. The third uses the same Vector.<Number> for input and output, then checks insufficient size and nonfinite input errors without mutation.

Use the SWF10 ASC runner from [the raw target tutorial](../swf10_shader_job/README.md), replacing the movie path with this source. Compare [trace](ShaderTextureMovie.trace.txt) in interpreter and real JIT.

The CPU profile snapshots declared textures before execution. BitmapData uses its actual dimensions and normalized straight RGBA channels. Raw inputs require width/height and sufficient finite cells (LE words for ByteArray). The common C sampler clamps at the edge for ShaderJob; alpha and rounding for all historical programs remain unverified. No compiled fixture is tracked.

In verifyWideChannels, prepare 24 consecutive numbers, 12 per row. wideProgram declares 1–4 channels but performs an RGBA sample, dividing every result lane by R of the full-mask scalar uniform. The uniform type consumes one cell; its tail is zero. Vector and ByteArray receive exactly 24 numbers and 96 bytes; every cell is compared. The last call with physical=true uses RGBA division without R broadcast on a single-channel texture. The wide-padding trace confirms all 24 numbers in both targets. In verifyPaddingFailure a real zero divisor and publishing all four lanes both raise ArgumentError #2004, preserving target length and contents. All four historical PBJ float1–4 programs pass the C test; see the [shared plan](../../../doc/PBJ_SAMPLE_PLAN.md) for admission boundaries.

An additional 150-sample call crosses two native slice boundaries; it compares the complete Vector and ByteArray. verifyLateFailure encounters a zero input to RCP at index 70, after the first successful slice. The old target remains unchanged; adjusting the source and rerunning synchronously returns all 130 values. [Shared range grid](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_RANGE.md).

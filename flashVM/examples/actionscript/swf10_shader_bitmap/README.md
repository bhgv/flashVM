# ShaderJob BitmapData output (SWF 10)

[Русский](README.ru.md) · [ShaderJob API](../../../doc/AVM2_SWF10_SHADER_JOB.md)

Open [ShaderBitmapMovie.as](ShaderBitmapMovie.as). It constructs PBJ records using ByteArray, executes a float3 constant-output shader on a 2 × 1 BitmapData, and switches to RGBA (transparent and opaque targets). The bitmap dimensions, rather than ShaderJob.width/height, select the grid. It verifies error 2162 for output float1/2, error 2004 for an invalid target and error 2015 for disposed storage.

Build with the SWF10 ASC runner described in [ShaderJob raw target tutorial](../swf10_shader_job/README.md), replacing the movie path with this source. Compare with [trace](ShaderBitmapMovie.trace.txt). No compiled SWF is tracked.

The example exercises the native C grid and RGBA8 path in both interpreter and real JIT. Historical nonopaque color/rounding comparisons remain open.

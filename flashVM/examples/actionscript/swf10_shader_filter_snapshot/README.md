# Private ShaderFilter assignment snapshot (SWF 10)

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [Raster tutorial](../swf10_shader_filter_apply/README.md)

[ShaderFilterSnapshotMovie.as](ShaderFilterSnapshotMovie.as) tests that filter.shader still returns the public Shader, while the executor uses the privately captured program, numeric parameter arrays and image bindings. Modify a live uniform and bytecode, then a second image binding. Each change affects the filter only after reassigning shader. A sparse array captures its holes (zero at execution); subsequent mutation of the original array does not change it. Replacing the whole descriptor ignores the replacement and uses the original metadata or zero. The first call uses a smaller zero-origin sourceRect and fractional destination coordinates; the source stays whole and destination is converted to an AS3 int.

Use the SWF 10 ASC runner from [ShaderJob](../swf10_shader_job/README.md) with this source. Compare [trace](ShaderFilterSnapshotMovie.trace.txt) in interpreter and real JIT.

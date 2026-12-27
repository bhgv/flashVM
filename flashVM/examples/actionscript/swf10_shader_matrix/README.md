# Matrix uniforms and ShaderJob

[Русский](README.ru.md) · [C90 plan](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_matrix/README.md)

[ShaderMatrixMovie.as](ShaderMatrixMovie.as) creates version-1 PBJ directly in a ByteArray, supplies a column-major matrix2x2 and a vector, and runs both matrix-vector orientations through ShaderJob. It also checks matrix defaults and the matrix3x3/4x4 shapes. Short matrix arrays are zero-padded; a nonnumeric cell preserves the previous result on failure. Compile and execute with the [source-only ASC harness](../../../tests/fixtures/avm2/swf10/run_asc_trace.py) and SWF version 10; it compares the [trace](ShaderMatrixMovie.trace.txt) in interpreter and native JIT modes. Historical GPU precision and asynchronous execution are not claimed.

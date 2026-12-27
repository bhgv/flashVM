# String vectors and AMF3 class aliases

[Русский](README.ru.md) · [Typed data API](../../../doc/AVM2_SWF10_CONTAINERS.md)

Compile [StringVectorMovie.as](StringVectorMovie.as) to SWF 10 using the existing source fixture runner. The movie tests both String and nested String vectors, nullable defaults, conversion, fixed length, counted UTF-8 data (including Cyrillic and embedded NUL), type reflection, exact AMF3 bytes and shared object identity.

## Run

From the configured FlashVM build directory, with the pinned ASC checkout supplied via `FVM_RUFFLE_ASC_ROOT`:

```sh
cmake --build . --target flashvm_tests_avm2_string_vectors
ctest -V -R '^flashvm_tests_avm2_string_vectors(_swf9)?$'
```

The runner compiles optimized and unoptimized AS3 and compares [the trace](StringVectorMovie.trace.txt) in both engines for AUTO, FP10.0 and FP10.1. SWF 9 and FP9 are rejected.

## AMF3

1. Allocate `new Vector.<String>(2, true)`, set its first element to `"x"`, leave the other null.
2. Write to ByteArray. The wire marker is 16, followed by 5 (two inline elements), 1 (fixed), 1 (empty alias), 6, 3, 120 (String "x"), 1 (null).
3. Without an alias it reads back as Vector.<Object>. Register `registerClassAlias("text", String)` on both sides to preserve the concrete type; the wire then includes the UTF-8 alias.
4. Serialize `[fixed, fixed]` and observe that the decoded graph contains two references to one independent, fixed String vector.

The type-name rule follows [AMF3 §3.15](https://rtmp.veriskope.com/pdf/amf3-file-format-spec.pdf) and the [AVMPlus serializer](https://github.com/adobe/avmplus/blob/858d034a3bd3a54d9b70909386435cf4aec81d21/core/AvmSerializer.cpp#L707-L730). The fixture uses authored bytes, not a recorded proprietary SWF. No binary is installed or tracked. Nested vectors are not yet supported by the AMF3 codec.

[Vector implementation](../../../src/avm2/vector_types.cpp) · [Wire alias handling](../../../src/avm2/vector_amf.cpp).

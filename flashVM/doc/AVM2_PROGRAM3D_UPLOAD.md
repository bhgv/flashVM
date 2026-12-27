# Program3D.upload

[Русский](AVM2_PROGRAM3D_UPLOAD.ru.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.md) · [C API](FVM_GRAPHICS_PROGRAM_UPLOAD.md)

```actionscript
public function upload(vertexProgram:ByteArray, fragmentProgram:ByteArray):void
```

Both arguments are complete non-null AGAL1 ByteArray spans (stage 0 and 1), 1–4807 bytes checked before decode; the decoder further requires exact header and records. Reads absolute zero, independent of position and endian. TypeError for wrong/null input; ArgumentError for unsupported or malformed bytecode/link, Error for expired device. No return value. The pair is replaced only on success and the source is not retained.

FP11.0/SWF13; owner thread only; synchronous. See the complete Stage3DMovie example.

```actionscript
program.upload(vertexBytes, fragmentBytes);
```

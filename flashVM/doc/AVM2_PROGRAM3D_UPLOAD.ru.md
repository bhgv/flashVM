# Program3D.upload

[English](AVM2_PROGRAM3D_UPLOAD.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.ru.md) · [C API](FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md)

```actionscript
public function upload(vertexProgram:ByteArray, fragmentProgram:ByteArray):void
```

Оба аргумента — полные ненулевые диапазоны ByteArray AGAL1 (стадии 0 и 1), 1–4807 байт проверяются до декодирования; декодер требует точный заголовок и команды. Чтение с абсолютного нуля независимо от position и endian. TypeError при неверном/null входе; ArgumentError при неправильном/неподдержанном коде или связи, Error при истечении устройства. Значения не возвращает. Пара меняется только при успехе, источник не удерживается.

FP11.0/SWF13; только поток владельца; синхронный вызов. См. полный пример Stage3DMovie.

```actionscript
program.upload(vertexBytes, fragmentBytes);
```

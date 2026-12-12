# swl abc

[Русский](swl_abc.ru.md) · [SWL overview](README.md)

`swl abc OUTPUT INPUT [--uncompressed]` packages one compiled ABC 46.16
file as an AVM2 SWF 9 movie. The ABC initializer runs on the first frame.
The default container is CWS with zlib. Pass `--uncompressed` for FWS.
The built-in stage is 640×480 pixels at 12 frames per second.

INPUT supplies the bytecode and OUTPUT is the movie path. Use separate
paths to preserve the input. The command is available in SWL 0.3.20.
It returns 0 for success, 1 for input, packaging or output errors,
and 2 for invalid arguments. It opens OUTPUT after packaging.
An output I/O error can leave an incomplete file.

```sh
swl abc sample.swf sample.abc
```

Open the resulting movie in a player with AVM2 support. Remove it when
finished. For an example that creates sample.abc from source, see the
[FIR tutorial](../fir/v1/doc/fir1_abc.md). For multiple ABC blocks or a
document class, call the [library packager](swl_link_abc_movie.md).

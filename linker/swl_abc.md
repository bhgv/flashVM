# swl abc

[Русский](swl_abc.ru.md) · [SWL overview](README.md)

`swl abc OUTPUT INPUT [--swf-version 9|10|11|12|13] [--uncompressed|--zws]` packages one compiled ABC 46.16
file as an AVM2 SWF 9 movie. The ABC initializer runs on the first frame.
The default container is CWS with zlib. Pass `--uncompressed` for FWS.
The built-in stage is 550×400 pixels at 12 frames per second.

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

SWL 0.3.34: `--swf-version 9|10|11|12|13` selects the authored container,
default 9. `--zws` requires `--swf-version 13` and the built encoder;
`--uncompressed` and `--zws` are mutually exclusive. Duplicate or invalid
options return 2 before opening files. A valid request with no compiled
encoder returns 1 without modifying the output. [Extended C API](swl_link_abc_movie_ex.md).

Also: `--document-class NAME` binds the document class and sets lazy DoABC;
`--size WIDTH HEIGHT` selects 1–3276 pixels, `--fps RATE` selects 1–255 fps.
Without them the original eager one-frame 550×400 at 12 fps is unchanged.

SWL 0.3.35: `--scene PLAN.swlp` selects a prepared multi-frame
[SWLP1 plan](swl_link_scene.md). The plan supplies frame rate, stage is
1000×600; `--size` and `--fps` are conflicts. Select 10–13 for plans with
a `W` record. A lower version is rejected before writer.
[Scene and SWC project contract](swl_link_abc_scene_ex.md).
